// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

/* Platform trust and minimal C ABI bridge for runtime/tls.vok.
 *
 * All TLS session, plaintext buffering, credential, alias, OCSP stapling, and
 * Linux root-bundle logic lives in memory-safe Vok (runtime/tls.vok). This file
 * holds only the irreducible OS/C ABI layer:
 *   - volatile zeroization that the optimizer cannot eliminate;
 *   - the Vok_StreamLayer vtable and Vok_TaskDefer hook pointing to tls.vok;
 *   - weak / GetProcAddress dispatch to the optional sdk/sys/tls.vok callbacks;
 *   - POSIX directory scan for SSL_CERT_DIR, CSPRNG, and wall clock;
 *   - macOS SecTrust and Windows CryptoAPI native certificate-chain evaluation. */
#include "stream.h"
#include "runtime.h"
#ifdef _WIN32
#include "win32.h"
#include <wincrypt.h>
#else
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <errno.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef __APPLE__
#include <dlfcn.h>
#include <sys/random.h>
#include <CoreFoundation/CoreFoundation.h>
#include <Security/SecCertificate.h>
#include <Security/SecPolicy.h>
#include <Security/SecTrust.h>
#endif
#include <uv.h>

enum { VOK_TLS_PROTOCOL = -46000, VOK_TLS_VERIFY = -47000, VOK_TLS_LAST = -47999, UNTRUSTED = 27 };

void vok_tls_secure_zero(void *ptr, int64_t n) {
    if (!ptr || n <= 0) return;
    volatile unsigned char *p = (volatile unsigned char *)ptr;
    while (n--) *p++ = 0;
}

/* Layer and task-defer callbacks implemented in runtime/tls.vok. */
int64_t vok_tls_layer_read(int32_t *status, Vok_Context *context, void *state, int64_t handle, int64_t limit, Vok_OwnedSlice *out);
int64_t vok_tls_layer_write(int32_t *status, Vok_Context *context, void *state, int64_t handle, const void *data, int64_t length);
void vok_tls_layer_finish(int32_t *status, Vok_Context *context, void *state, int64_t handle);
void vok_tls_layer_shutdown(int32_t *status, Vok_Context *context, void *state, int64_t handle);
void vok_tls_layer_release(void *state);
const char *vok_tls_layer_describe(int64_t code);
int vok_tls_layer_pending(void *state);
void vok_tls_credentials_end(Vok_Context *context, Vok_TaskDefer *end);

static const Vok_StreamLayer engine_layer = {
    vok_tls_layer_read, vok_tls_layer_write, vok_tls_layer_finish, vok_tls_layer_shutdown, vok_tls_layer_release,
    vok_tls_layer_describe, VOK_TLS_PROTOCOL, VOK_TLS_LAST, vok_tls_layer_pending,
};

void vok_tls_register_layer(void) { vok_stream_describes(&engine_layer); }
int64_t vok_tls_install_layer(int32_t *status, int64_t handle, void *engine) {
    return vok_stream_layer(status, handle, &engine_layer, engine);
}
void *vok_tls_layer_state(int32_t *status, int64_t handle) {
    return vok_stream_layer_state(status, handle, &engine_layer);
}
void vok_tls_defer_credentials(Vok_Context *context, Vok_TaskDefer *defer) {
    defer->run = vok_tls_credentials_end;
    vok_task_defer(context, defer);
}

int64_t vok_tls_uv_err(int32_t which) {
    switch (which) {
        case 1: return UV_EINVAL;
        case 2: return UV_ENOMEM;
        case 3: return UV_EPIPE;
        case 4: return UV_ECONNRESET;
        case 5: return UV_EAGAIN;
        default: return UV_EINVAL;
    }
}

int64_t vok_tls_entropy64(void *out) {
    return getentropy(out, 64) ? -errno : 0;
}

int64_t vok_tls_realtime_ms(int64_t *out) {
    struct timespec now;
    if (clock_gettime(CLOCK_REALTIME, &now)) return -errno;
    *out = (int64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
    return 0;
}

int64_t vok_tls_roots_dir(const char *path, char *into, int64_t used, int64_t limit) {
#ifdef _WIN32
    (void)path; (void)into; (void)limit;
    return used;
#else
    DIR *folder = opendir(path);
    if (!folder) return used;
    char file[4096]; struct stat about; struct dirent *entry;
    while ((entry = readdir(folder)) && used < limit) {
        if (entry->d_name[0] == '.') continue;
        if (snprintf(file, sizeof file, "%s/%s", path, entry->d_name) >= (int)sizeof file) continue;
        if (stat(file, &about) != 0 || !S_ISREG(about.st_mode)) continue;
        int fd = open(file, O_RDONLY | O_CLOEXEC);
        if (fd < 0) continue;
        int64_t before = used;
        while (used < limit) {
            ssize_t count = read(fd, into + used, (size_t)(limit - used));
            if (count < 0 && errno == EINTR) continue;
            if (count <= 0) break;
            used += count;
        }
        close(fd);
        if (used > before && used < limit) into[used++] = '\n';
    }
    closedir(folder);
    return used;
#endif
}

/* Optional engine callbacks defined by sdk/sys/tls.vok when a program imports vok/tls. */
#if defined(_WIN32) || defined(__APPLE__)
typedef void (*EngineEntry)(void);
static const char *const engine_names[15] = {
    "vok_tls_begin", "vok_tls_accept", "vok_tls_name", "vok_tls_choose", "vok_tls_check",
    "vok_tls_output", "vok_tls_feed", "vok_tls_plain", "vok_tls_describe", "vok_tls_send",
    "vok_tls_end", "vok_tls_eof", "vok_tls_peer", "vok_tls_verdict", "vok_tls_mark",
};
static EngineEntry _Atomic engine_slots[15];
uint64_t vok_tls_engine_fn(int32_t index) {
    if (index < 0 || index >= 15) return 0;
    EngineEntry found = atomic_load_explicit(&engine_slots[index], memory_order_acquire);
    if (!found) {
#ifdef _WIN32
        found = (EngineEntry)GetProcAddress(vok_win32_runtime(), engine_names[index]);
#else
        found = (EngineEntry)dlsym(RTLD_DEFAULT, engine_names[index]);
#endif
        if (!found) { fprintf(stderr, "vok: the runtime exports no %s (sdk/sys/tls.vok)\n", engine_names[index]); abort(); }
        atomic_store_explicit(&engine_slots[index], found, memory_order_release);
    }
    return (uint64_t)(uintptr_t)found;
}
#else
#define ENGINE_ENTRY __attribute__((weak))
ENGINE_ENTRY int64_t vok_tls_begin(int32_t *, Vok_Context *, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_accept(int32_t *, Vok_Context *, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_name(int32_t *, Vok_Context *, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_choose(int32_t *, Vok_Context *, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_check(int32_t *, Vok_Context *, int64_t, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_output(int32_t *, Vok_Context *, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_feed(int32_t *, Vok_Context *, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_plain(int32_t *, Vok_Context *, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_describe(int32_t *, Vok_Context *, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_send(int32_t *, Vok_Context *, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_end(int32_t *, Vok_Context *, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_eof(int32_t *, Vok_Context *, int64_t);
ENGINE_ENTRY int64_t vok_tls_peer(int32_t *, Vok_Context *, int64_t, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_verdict(int32_t *, Vok_Context *, int64_t, int64_t, int64_t);
ENGINE_ENTRY int64_t vok_tls_mark(int32_t *, Vok_Context *);
uint64_t vok_tls_engine_fn(int32_t index) {
    switch (index) {
        case 0: return (uint64_t)(uintptr_t)vok_tls_begin;
        case 1: return (uint64_t)(uintptr_t)vok_tls_accept;
        case 2: return (uint64_t)(uintptr_t)vok_tls_name;
        case 3: return (uint64_t)(uintptr_t)vok_tls_choose;
        case 4: return (uint64_t)(uintptr_t)vok_tls_check;
        case 5: return (uint64_t)(uintptr_t)vok_tls_output;
        case 6: return (uint64_t)(uintptr_t)vok_tls_feed;
        case 7: return (uint64_t)(uintptr_t)vok_tls_plain;
        case 8: return (uint64_t)(uintptr_t)vok_tls_describe;
        case 9: return (uint64_t)(uintptr_t)vok_tls_send;
        case 10: return (uint64_t)(uintptr_t)vok_tls_end;
        case 11: return (uint64_t)(uintptr_t)vok_tls_eof;
        case 12: return (uint64_t)(uintptr_t)vok_tls_peer;
        case 13: return (uint64_t)(uintptr_t)vok_tls_verdict;
        case 14: return (uint64_t)(uintptr_t)vok_tls_mark;
        default: return 0;
    }
}
#endif

#if defined(__APPLE__) || defined(_WIN32)
typedef int64_t (*PeerFn)(int32_t *, Vok_Context *, int64_t, int64_t, int64_t, int64_t);
enum {
    MOST_PEER_CERTIFICATES = 32, MOST_PEER_CERTIFICATE_BYTES = 65536,
    EXPIRED = 10, ALONE_SELF_SIGNED = 18, SELF_SIGNED_IN_CHAIN = 19, NO_LOCAL_ISSUER = 20, NO_LEAF_ISSUER = 21
};
#endif

#ifdef __APPLE__
typedef struct Judged { SecTrustRef trust; int unanchored; } Judged;
static int32_t darwin_evaluate(void *data) {
    Judged *judged = data; CFErrorRef error = NULL;
    Boolean accepted = SecTrustEvaluateWithError(judged->trust, &error);
    CFIndex code = error ? CFErrorGetCode(error) : 0;
    if (error) CFRelease(error);
    if (accepted) return 0;
    if (code == errSecCertificateExpired) return VOK_TLS_VERIFY - EXPIRED;
    SecPolicyRef basic = SecPolicyCreateBasicX509();
    int anchored = !basic || SecTrustSetPolicies(judged->trust, basic) != errSecSuccess || SecTrustEvaluateWithError(judged->trust, NULL);
    if (basic) CFRelease(basic);
    return VOK_TLS_VERIFY - (anchored ? UNTRUSTED : judged->unanchored);
}
static int unanchored(CFArrayRef chain) {
    CFIndex count = CFArrayGetCount(chain);
    if (count == 0) return UNTRUSTED;
    SecCertificateRef last = (SecCertificateRef)CFArrayGetValueAtIndex(chain, count - 1);
    CFDataRef subject = SecCertificateCopyNormalizedSubjectSequence(last), issuer = SecCertificateCopyNormalizedIssuerSequence(last);
    int self = subject && issuer && CFEqual(subject, issuer);
    if (subject) CFRelease(subject);
    if (issuer) CFRelease(issuer);
    return self ? (count == 1 ? ALONE_SELF_SIGNED : SELF_SIGNED_IN_CHAIN) : (count == 1 ? NO_LEAF_ISSUER : NO_LOCAL_ISSUER);
}
int64_t vok_tls_native_judge(int32_t *status, Vok_Context *context, int64_t id, int64_t unchecked, const char *host) {
    PeerFn peer = (PeerFn)(uintptr_t)vok_tls_engine_fn(12);
    CFMutableArrayRef chain = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    uint8_t *der = malloc(MOST_PEER_CERTIFICATE_BYTES);
    if (!chain || !der) { if (chain) CFRelease(chain); free(der); *status = VOK_FAULT_MEMORY; return 0; }
    int ready = 1;
    for (int64_t index = 0; ready && index < MOST_PEER_CERTIFICATES; index++) {
        int64_t size = peer(status, context, id, index, (int64_t)(uintptr_t)der, MOST_PEER_CERTIFICATE_BYTES);
        if (*status || size == 0) break;
        CFDataRef data = size <= MOST_PEER_CERTIFICATE_BYTES ? CFDataCreate(kCFAllocatorDefault, der, size) : NULL;
        SecCertificateRef value = data ? SecCertificateCreateWithData(kCFAllocatorDefault, data) : NULL;
        if (data) CFRelease(data);
        if (value) { CFArrayAppendValue(chain, value); CFRelease(value); } else ready = 0;
    }
    free(der);
    CFStringRef name = unchecked ? NULL : CFStringCreateWithCString(kCFAllocatorDefault, host, kCFStringEncodingUTF8);
    SecPolicyRef policy = ready && !*status && (unchecked || name) ? SecPolicyCreateSSL(true, name) : NULL;
    if (name) CFRelease(name);
    SecTrustRef trust = NULL;
    if (policy && SecTrustCreateWithCertificates(chain, policy, &trust) != errSecSuccess) { if (trust) CFRelease(trust); trust = NULL; }
    if (trust && SecTrustSetNetworkFetchAllowed(trust, false) != errSecSuccess) { CFRelease(trust); trust = NULL; }
    Judged judged = {trust, unanchored(chain)};
    CFRelease(chain); if (policy) CFRelease(policy);
    int64_t result = VOK_TLS_VERIFY - UNTRUSTED;
    if (trust && !*status) result = vok_native_work(status, context, darwin_evaluate, &judged);
    if (trust) CFRelease(trust);
    return *status ? 0 : result;
}
#elif defined(_WIN32)
typedef struct Judged { const CERT_CONTEXT *leaf; HCERTSTORE sent; WCHAR host[256]; int named; int unanchored; } Judged;
static int32_t win32_evaluate(void *data) {
    Judged *judged = data;
    static char server[] = szOID_PKIX_KP_SERVER_AUTH;
    LPSTR usages[] = {server};
    CERT_CHAIN_PARA wanted; memset(&wanted, 0, sizeof wanted); wanted.cbSize = sizeof wanted;
    wanted.RequestedUsage.dwType = USAGE_MATCH_TYPE_OR;
    wanted.RequestedUsage.Usage.cUsageIdentifier = 1; wanted.RequestedUsage.Usage.rgpszUsageIdentifier = usages;
    const CERT_CHAIN_CONTEXT *chain = NULL;
    if (!CertGetCertificateChain(NULL, judged->leaf, NULL, judged->sent, &wanted, 0, NULL, &chain)) return VOK_TLS_VERIFY - UNTRUSTED;
    SSL_EXTRA_CERT_CHAIN_POLICY_PARA tls; memset(&tls, 0, sizeof tls); tls.cbSize = sizeof tls;
    tls.dwAuthType = AUTHTYPE_SERVER;
    if (judged->named) tls.pwszServerName = judged->host; else tls.fdwChecks = 0x1000;
    CERT_CHAIN_POLICY_PARA policy; memset(&policy, 0, sizeof policy); policy.cbSize = sizeof policy; policy.pvExtraPolicyPara = &tls;
    CERT_CHAIN_POLICY_STATUS found; memset(&found, 0, sizeof found); found.cbSize = sizeof found;
    BOOL answered = CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain, &policy, &found);
    CertFreeCertificateChain(chain);
    if (!answered) return VOK_TLS_VERIFY - UNTRUSTED;
    switch ((HRESULT)found.dwError) {
        case 0: return 0;
        case CERT_E_EXPIRED: return VOK_TLS_VERIFY - EXPIRED;
        case CERT_E_UNTRUSTEDROOT: case CERT_E_CHAINING: return VOK_TLS_VERIFY - judged->unanchored;
        case CERT_E_CN_NO_MATCH: return VOK_TLS_VERIFY - 62;
        case CERT_E_WRONG_USAGE: return VOK_TLS_VERIFY - 26;
        default: return VOK_TLS_VERIFY - UNTRUSTED;
    }
}
int64_t vok_tls_native_judge(int32_t *status, Vok_Context *context, int64_t id, int64_t unchecked, const char *host) {
    PeerFn peer = (PeerFn)(uintptr_t)vok_tls_engine_fn(12);
    Judged judged; memset(&judged, 0, sizeof judged);
    judged.sent = CertOpenStore(CERT_STORE_PROV_MEMORY, 0, 0, CERT_STORE_CREATE_NEW_FLAG, NULL);
    uint8_t *der = malloc(MOST_PEER_CERTIFICATE_BYTES);
    if (!judged.sent || !der) { if (judged.sent) CertCloseStore(judged.sent, 0); free(der); *status = VOK_FAULT_MEMORY; return 0; }
    const CERT_CONTEXT *last = NULL;
    int ready = 1; int64_t count = 0;
    for (int64_t index = 0; ready && index < MOST_PEER_CERTIFICATES; index++) {
        int64_t size = peer(status, context, id, index, (int64_t)(uintptr_t)der, MOST_PEER_CERTIFICATE_BYTES);
        if (*status || size == 0) break;
        const CERT_CONTEXT *at = NULL;
        if (size > MOST_PEER_CERTIFICATE_BYTES
            || !CertAddEncodedCertificateToStore(judged.sent, X509_ASN_ENCODING, der, (DWORD)size, CERT_STORE_ADD_ALWAYS, &at)) { ready = 0; break; }
        if (last && last != judged.leaf) CertFreeCertificateContext(last);
        if (!judged.leaf) judged.leaf = at;
        last = at; count++;
    }
    free(der);
    int self = last && CertCompareCertificateName(X509_ASN_ENCODING, &last->pCertInfo->Subject, &last->pCertInfo->Issuer);
    judged.unanchored = self ? (count == 1 ? ALONE_SELF_SIGNED : SELF_SIGNED_IN_CHAIN) : (count == 1 ? NO_LEAF_ISSUER : NO_LOCAL_ISSUER);
    judged.named = !unchecked;
    if (judged.named && !MultiByteToWideChar(CP_UTF8, 0, host, -1, judged.host, 256)) ready = 0;
    int64_t result = VOK_TLS_VERIFY - UNTRUSTED;
    if (ready && judged.leaf && !*status) result = vok_native_work(status, context, win32_evaluate, &judged);
    if (last && last != judged.leaf) CertFreeCertificateContext(last);
    if (judged.leaf) CertFreeCertificateContext(judged.leaf);
    CertCloseStore(judged.sent, 0);
    return *status ? 0 : result;
}
#else
int64_t vok_tls_native_judge(int32_t *status, Vok_Context *context, int64_t id, int64_t unchecked, const char *host) {
    (void)status; (void)context; (void)id; (void)unchecked; (void)host;
    return 0;
}
#endif
