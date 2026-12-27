/* SPDX-FileCopyrightText: 2026 Giz Inc. */
/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Minimal C99 host for the Stage-1 bootstrap compiler (stage1.c + rt.h).
 *
 * Implements the three SDK index hooks declared by compiler/sdk_sources.vok,
 * builds a VOK-PACKAGE-1 request from a package manifest (such as
 * compiler/package.json), invokes vok_compiler_compile, and writes the emitted
 * LLVM IR to disk.
 *
 * Usage:
 *   stage1 --emit-llvm-package <manifest.json> -o <out.ll> [sdk options]
 *   stage1 --emit-runtime-package <target> <manifest.json> -o <out.ll> [sdk options]
 * SDK options:
 *   --sdk-bundle <file.sdk>
 *   --sdk-manifest <sdk/package.json> [--sdk-pin <compiler/sdk.pin>]
 */
#include "rt.h"

extern int64_t vok_compiler_compile(
    int64_t status, int64_t context, int64_t input, int64_t size,
    int64_t workspace, int64_t words, int64_t output, int64_t output_words
);

/* Workspace slot indices matching compiler/layout.vok */
#define W_ERROR           2
#define W_OUTPUT          11
#define W_OUTPUT_REQUIRED 76
#define W_SDK_AT          95

/* --- Tiny buffer builder --- */
typedef struct {
    uint8_t *data;
    int64_t len;
    int64_t cap;
} Buf;

static void buf_reserve(Buf *b, int64_t need) {
    if (b->len + need <= b->cap) return;
    int64_t nc = b->cap ? b->cap * 2 : 4096;
    while (nc < b->len + need) nc *= 2;
    b->data = (uint8_t *)vok_xrealloc(b->data, (size_t)nc);
    b->cap = nc;
}

static void buf_put(Buf *b, const void *p, int64_t n) {
    if (n <= 0) return;
    buf_reserve(b, n);
    memcpy(b->data + b->len, p, (size_t)n);
    b->len += n;
}

static void buf_str(Buf *b, const char *s) { buf_put(b, s, (int64_t)strlen(s)); }
static void buf_byte(Buf *b, char c) { buf_put(b, &c, 1); }

static void buf_num(Buf *b, int64_t v) {
    char tmp[32];
    int n = snprintf(tmp, sizeof(tmp), "%lld", (long long)v);
    buf_put(b, tmp, n);
}

static uint8_t *read_file(const char *path, int64_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "stage1-host: cannot open %s\n", path); exit(1); }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) vok_trap("ftell failed");
    uint8_t *p = (uint8_t *)vok_xmalloc((size_t)sz + 1);
    size_t got = fread(p, 1, (size_t)sz, f);
    fclose(f);
    p[got] = '\0';
    *out_len = (int64_t)got;
    return p;
}

static char *dirname_dup(const char *path) {
    const char *sl = strrchr(path, '/');
    if (!sl) { char *d = (char *)vok_xmalloc(2); d[0]='.'; d[1]='\0'; return d; }
    size_t n = (size_t)(sl - path);
    if (n == 0) n = 1;
    char *d = (char *)vok_xmalloc(n + 1);
    memcpy(d, path, n);
    d[n] = '\0';
    return d;
}

static char *join_dup(const char *dir, const char *rel, int64_t rel_len) {
    size_t dl = strlen(dir);
    char *p = (char *)vok_xmalloc(dl + (size_t)rel_len + 2);
    memcpy(p, dir, dl);
    p[dl] = '/';
    memcpy(p + dl + 1, rel, (size_t)rel_len);
    p[dl + 1 + (size_t)rel_len] = '\0';
    return p;
}

/* --- SDK module registry (optional, populated from --sdk-manifest) --- */
typedef struct {
    char *name;
    int64_t name_len;
} SdkMod;

static SdkMod *g_sdk_mods = NULL;
static int64_t g_sdk_count = 0;
static Buf g_sdk_bundle = {0};

typedef struct {
    char *key;
    int64_t key_len;
    char *val;
    int64_t val_len;
} SdkTableRow;

static uint8_t *g_sdk_table_raw = NULL;
static int64_t g_sdk_table_raw_len = 0;
static uint8_t *g_sdk_abi_raw = NULL;
static int64_t g_sdk_abi_raw_len = 0;
static SdkTableRow *g_sdk_table = NULL;
static int64_t g_sdk_table_count = 0;
static int64_t g_sdk_table_cap = 0;
static const char *g_sdk_prefix = NULL;
static int64_t g_sdk_prefix_len = 0;
static Buf g_sdk_ns_buf = {0};

static void add_table_row(const uint8_t *kd, int64_t kl, const uint8_t *vd, int64_t vl) {
    if (g_sdk_table_count == g_sdk_table_cap) {
        g_sdk_table_cap = g_sdk_table_cap ? g_sdk_table_cap * 2 : 64;
        g_sdk_table = (SdkTableRow *)vok_xrealloc(g_sdk_table, (size_t)g_sdk_table_cap * sizeof(SdkTableRow));
    }
    char *k = (char *)vok_xmalloc((size_t)kl + 1);
    char *v = (char *)vok_xmalloc((size_t)vl + 1);
    memcpy(k, kd, (size_t)kl); k[kl] = '\0';
    memcpy(v, vd, (size_t)vl); v[vl] = '\0';
    g_sdk_table[g_sdk_table_count].key = k;
    g_sdk_table[g_sdk_table_count].key_len = kl;
    g_sdk_table[g_sdk_table_count].val = v;
    g_sdk_table[g_sdk_table_count].val_len = vl;
    if (!g_sdk_prefix && kl == 6 && memcmp(k, "prefix", 6) == 0) {
        g_sdk_prefix = v;
        g_sdk_prefix_len = vl;
    }
    g_sdk_table_count++;
}

static void parse_sdk_table(const uint8_t *data, int64_t len) {
    free(g_sdk_table_raw);
    g_sdk_table_raw = (uint8_t *)vok_xmalloc((size_t)(len > 0 ? len : 1));
    if (len > 0) memcpy(g_sdk_table_raw, data, (size_t)len);
    g_sdk_table_raw_len = len;
    int64_t pos = 0;
    while (pos < len) {
        int64_t end = pos;
        while (end < len && data[end] != '\n') end++;
        int64_t lend = end;
        if (lend > pos && data[lend - 1] == '\r') lend--;
        if (lend > pos && data[pos] != '#') {
            int64_t eq = pos;
            while (eq < lend && data[eq] != '=') eq++;
            if (eq > pos && eq < lend) add_table_row(data + pos, eq - pos, data + eq + 1, lend - eq - 1);
        }
        pos = end + 1;
    }
}

static bool is_blank(uint8_t c) { return c == ' ' || c == '\t'; }

static void parse_sdk_abi(const uint8_t *data, int64_t len) {
    free(g_sdk_abi_raw);
    g_sdk_abi_raw = (uint8_t *)vok_xmalloc((size_t)(len > 0 ? len : 1));
    if (len > 0) memcpy(g_sdk_abi_raw, data, (size_t)len);
    g_sdk_abi_raw_len = len;
    int64_t pos = 0;
    while (pos < len) {
        int64_t end = pos;
        while (end < len && data[end] != '\n') end++;
        int64_t lend = end;
        if (lend > pos && data[lend - 1] == '\r') lend--;
        int64_t cur = pos;
        while (cur < lend && is_blank(data[cur])) cur++;
        if (lend - cur > 8 && memcmp(data + cur, "#define", 7) == 0 && is_blank(data[cur + 7])) {
            cur += 8;
            while (cur < lend && is_blank(data[cur])) cur++;
            if (lend - cur > 8 && memcmp(data + cur, "VOK_ABI_", 8) == 0) {
                int64_t ns = cur;
                int64_t sp = cur + 8;
                while (sp < lend && !is_blank(data[sp])) sp++;
                int64_t val = sp;
                while (val < lend && is_blank(data[val])) val++;
                int64_t vend = val;
                while (vend < lend && !is_blank(data[vend]) && data[vend] != '/') vend++;
                if (sp > ns + 8 && vend > val) add_table_row(data + ns, sp - ns, data + val, vend - val);
            }
        }
        pos = end + 1;
    }
}

static bool ns_buf_has(const char *name, int64_t nlen) {
    int64_t wlen = g_sdk_prefix_len + nlen;
    int64_t at = 0;
    while (at < g_sdk_ns_buf.len) {
        int64_t end = at;
        while (end < g_sdk_ns_buf.len && g_sdk_ns_buf.data[end] != ' ') end++;
        if (end - at == wlen && memcmp(g_sdk_ns_buf.data + at + g_sdk_prefix_len, name, (size_t)nlen) == 0) return true;
        at = end + 1;
    }
    return false;
}

static void build_sdk_namespaces(void) {
    g_sdk_ns_buf.len = 0;
    if (!g_sdk_prefix || g_sdk_prefix_len <= 0) return;
    for (int64_t i = 0; i < g_sdk_count; i++) {
        if (g_sdk_mods[i].name_len > 0 && !ns_buf_has(g_sdk_mods[i].name, g_sdk_mods[i].name_len)) {
            buf_put(&g_sdk_ns_buf, g_sdk_prefix, g_sdk_prefix_len);
            buf_put(&g_sdk_ns_buf, g_sdk_mods[i].name, g_sdk_mods[i].name_len);
            buf_byte(&g_sdk_ns_buf, ' ');
        }
    }
    for (int64_t i = 0; i < g_sdk_table_count; i++) {
        if (g_sdk_table[i].key_len > 5 && memcmp(g_sdk_table[i].key, "role.", 5) == 0
            && g_sdk_table[i].val_len > 0 && !ns_buf_has(g_sdk_table[i].val, g_sdk_table[i].val_len)) {
            buf_put(&g_sdk_ns_buf, g_sdk_prefix, g_sdk_prefix_len);
            buf_put(&g_sdk_ns_buf, g_sdk_table[i].val, g_sdk_table[i].val_len);
            buf_byte(&g_sdk_ns_buf, ' ');
        }
    }
}

int64_t vok_sdk_module_count(void) { return g_sdk_count; }

vok_bytes vok_sdk_module_name(int64_t index) {
    if (index < 0 || index >= g_sdk_count) return vb_empty();
    return vb_lit(g_sdk_mods[index].name, g_sdk_mods[index].name_len);
}

int64_t vok_sdk_module_index(vok_bytes name, int64_t from, int64_t to) {
    if (from < 0 || to > name.len || to < from) return -1;
    int64_t n = to - from;
    for (int64_t i = 0; i < g_sdk_count; i++) {
        if (g_sdk_mods[i].name_len == n && memcmp(g_sdk_mods[i].name, name.data + from, (size_t)n) == 0) {
            return i;
        }
    }
    return -1;
}

vok_bytes vok_sdk_table(void) {
    if (!g_sdk_table_raw || g_sdk_table_raw_len <= 0) return vb_empty();
    return vb_copy_raw(g_sdk_table_raw, g_sdk_table_raw_len);
}

vok_bytes vok_sdk_entry(vok_bytes key) {
    if (key.len == 4 && memcmp(key.data, "@abi", 4) == 0) {
        if (!g_sdk_abi_raw || g_sdk_abi_raw_len <= 0) return vb_empty();
        return vb_copy_raw(g_sdk_abi_raw, g_sdk_abi_raw_len);
    }
    for (int64_t i = 0; i < g_sdk_table_count; i++) {
        if (g_sdk_table[i].key_len == key.len && memcmp(g_sdk_table[i].key, key.data, (size_t)key.len) == 0) {
            return vb_lit(g_sdk_table[i].val, g_sdk_table[i].val_len);
        }
    }
    return vb_empty();
}

int64_t vok_sdk_is_namespace(vok_bytes text, int64_t from, int64_t to) {
    if (!g_sdk_prefix || g_sdk_prefix_len <= 0 || from < 0 || to > text.len || to - from < g_sdk_prefix_len) return 0;
    return memcmp(text.data + from, g_sdk_prefix, (size_t)g_sdk_prefix_len) == 0 ? 1 : 0;
}

int64_t vok_sdk_role_matches(vok_bytes role, vok_bytes text, int64_t from, int64_t to) {
    if (!g_sdk_prefix || g_sdk_prefix_len <= 0 || from < 0 || to > text.len || to - from <= g_sdk_prefix_len) return 0;
    if (memcmp(text.data + from, g_sdk_prefix, (size_t)g_sdk_prefix_len) != 0) return 0;
    int64_t slen = to - from - g_sdk_prefix_len;
    for (int64_t i = 0; i < g_sdk_table_count; i++) {
        if (g_sdk_table[i].key_len == 5 + role.len && memcmp(g_sdk_table[i].key, "role.", 5) == 0
            && memcmp(g_sdk_table[i].key + 5, role.data, (size_t)role.len) == 0) {
            return (g_sdk_table[i].val_len == slen
                && memcmp(text.data + from + g_sdk_prefix_len, g_sdk_table[i].val, (size_t)slen) == 0) ? 1 : 0;
        }
    }
    return 0;
}

vok_bytes vok_sdk_namespaces_text(void) {
    if (g_sdk_ns_buf.len <= 0) return vb_empty();
    return vb_copy_raw(g_sdk_ns_buf.data, g_sdk_ns_buf.len);
}

int64_t vok_sdk_namespaces_len(void) { return g_sdk_ns_buf.len; }

static void skip_ws(const char **p) {
    while (**p == ' ' || **p == '\t' || **p == '\r' || **p == '\n') (*p)++;
}

static char *parse_jstr(const char **p) {
    skip_ws(p);
    if (**p != '"') vok_trap("json: expected '\"'");
    (*p)++;
    Buf b = {0};
    while (**p && **p != '"') {
        if (**p == '\\') { (*p)++; buf_byte(&b, *(*p)++); }
        else buf_byte(&b, *(*p)++);
    }
    if (**p != '"') vok_trap("json: unterminated string");
    (*p)++;
    buf_byte(&b, '\0');
    return (char *)b.data;
}

static void skip_jval(const char **p) {
    skip_ws(p);
    if (**p == '"') { free(parse_jstr(p)); return; }
    if (**p == '{') {
        (*p)++; skip_ws(p);
        if (**p == '}') { (*p)++; return; }
        for (;;) {
            free(parse_jstr(p)); skip_ws(p);
            if (**p != ':') vok_trap("json: expected ':'");
            (*p)++; skip_jval(p); skip_ws(p);
            if (**p == ',') { (*p)++; continue; }
            if (**p == '}') { (*p)++; return; }
            vok_trap("json: bad object");
        }
    }
    if (**p == '[') {
        (*p)++; skip_ws(p);
        if (**p == ']') { (*p)++; return; }
        for (;;) {
            skip_jval(p); skip_ws(p);
            if (**p == ',') { (*p)++; continue; }
            if (**p == ']') { (*p)++; return; }
            vok_trap("json: bad array");
        }
    }
    while (**p && !strchr(",}] \t\r\n", **p)) (*p)++;
}

static char *parse_path_obj(const char **p) {
    skip_ws(p);
    if (**p != '{') vok_trap("json: expected object");
    (*p)++; skip_ws(p);
    char *path = NULL;
    if (**p != '}') {
        for (;;) {
            char *k = parse_jstr(p); skip_ws(p);
            if (**p != ':') vok_trap("json: expected ':'");
            (*p)++;
            if (strcmp(k, "path") == 0) path = parse_jstr(p);
            else skip_jval(p);
            free(k); skip_ws(p);
            if (**p == ',') { (*p)++; continue; }
            if (**p == '}') break;
            vok_trap("json: bad object");
        }
    }
    (*p)++;
    return path;
}

static char g_sdk_pin_names[64][64];
static int g_sdk_pin_count = 0;

static bool sdk_allowed(const char *short_name) {
    if (g_sdk_pin_count == 0) return true;
    for (int i = 0; i < g_sdk_pin_count; i++) {
        if (strcmp(g_sdk_pin_names[i], short_name) == 0) return true;
    }
    return false;
}

static void load_sdk_pin(const char *path) {
    int64_t len = 0;
    uint8_t *raw = read_file(path, &len);
    const char *p = (const char *)raw;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (!*p) break;
        const char *ns = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') p++;
        size_t nl = (size_t)(p - ns);
        if (nl > 0 && nl < 63 && g_sdk_pin_count < 64) {
            memcpy(g_sdk_pin_names[g_sdk_pin_count], ns, nl);
            g_sdk_pin_names[g_sdk_pin_count][nl] = '\0';
            g_sdk_pin_count++;
        }
        while (*p && *p != '\n') p++;
    }
    free(raw);
}

static void load_sdk_manifest(const char *path) {
    int64_t len = 0;
    uint8_t *raw = read_file(path, &len);
    char *dir = dirname_dup(path);
    const char *p = (const char *)raw;
    int64_t cap = 0;
    skip_ws(&p);
    if (*p != '{') vok_trap("sdk manifest: expected object");
    p++; skip_ws(&p);
    while (*p && *p != '}') {
        char *k = parse_jstr(&p); skip_ws(&p);
        if (*p != ':') vok_trap("sdk manifest: expected ':'");
        p++;
        if (strcmp(k, "vok") == 0) {
            skip_ws(&p); p++; skip_ws(&p);
            while (*p && *p != '}') {
                char *vk = parse_jstr(&p); skip_ws(&p); p++;
                if (strcmp(vk, "modules") == 0) {
                    skip_ws(&p); p++; skip_ws(&p);
                    while (*p && *p != '}') {
                        char *mn = parse_jstr(&p); skip_ws(&p); p++;
                        char *mp = parse_path_obj(&p);
                        if (strncmp(mn, "_vok_sdk_", 9) == 0 && mp && sdk_allowed(mn + 9)) {
                            const char *short_name = mn + 9;
                            int64_t sn_len = (int64_t)strlen(short_name);
                            if (g_sdk_count == cap) {
                                cap = cap ? cap * 2 : 64;
                                g_sdk_mods = (SdkMod *)vok_xrealloc(g_sdk_mods, (size_t)cap * sizeof(SdkMod));
                            }
                            g_sdk_mods[g_sdk_count].name = (char *)vok_xmalloc((size_t)sn_len + 1);
                            memcpy(g_sdk_mods[g_sdk_count].name, short_name, (size_t)sn_len + 1);
                            g_sdk_mods[g_sdk_count].name_len = sn_len;
                            g_sdk_count++;

                            char *fp = join_dup(dir, mp, (int64_t)strlen(mp));
                            int64_t fsz = 0;
                            uint8_t *fd = read_file(fp, &fsz);
                            buf_put(&g_sdk_bundle, short_name, sn_len);
                            buf_byte(&g_sdk_bundle, '\n');
                            buf_num(&g_sdk_bundle, fsz);
                            buf_byte(&g_sdk_bundle, '\n');
                            buf_put(&g_sdk_bundle, fd, fsz);
                            buf_byte(&g_sdk_bundle, '\n');
                            free(fd); free(fp);
                        }
                        free(mn); free(mp);
                        skip_ws(&p); if (*p == ',') p++;
                    }
                    p++;
                } else {
                    skip_jval(&p);
                }
                free(vk); skip_ws(&p); if (*p == ',') p++;
            }
            p++;
        } else {
            skip_jval(&p);
        }
        free(k); skip_ws(&p); if (*p == ',') p++;
    }
    char *tp = join_dup(dir, "compiler.table", 14);
    FILE *tf = fopen(tp, "rb");
    if (tf) {
        fclose(tf);
        int64_t tsz = 0;
        uint8_t *td = read_file(tp, &tsz);
        buf_put(&g_sdk_bundle, "@table\n", 7);
        buf_num(&g_sdk_bundle, tsz);
        buf_byte(&g_sdk_bundle, '\n');
        buf_put(&g_sdk_bundle, td, tsz);
        buf_byte(&g_sdk_bundle, '\n');
        parse_sdk_table(td, tsz);
        free(td);
    }
    free(tp);
    char *ap = join_dup(dir, "../runtime/abi.h", 16);
    FILE *af = fopen(ap, "rb");
    if (af) {
        fclose(af);
        int64_t asz = 0;
        uint8_t *ad = read_file(ap, &asz);
        buf_put(&g_sdk_bundle, "@abi\n", 5);
        buf_num(&g_sdk_bundle, asz);
        buf_byte(&g_sdk_bundle, '\n');
        buf_put(&g_sdk_bundle, ad, asz);
        buf_byte(&g_sdk_bundle, '\n');
        parse_sdk_abi(ad, asz);
        free(ad);
    }
    free(ap);
    build_sdk_namespaces();
    free(dir);
    free(raw);
}

static int64_t read_dec(const uint8_t *p, int64_t end, int64_t *pos);

static void load_sdk_bundle(const char *path) {
    g_sdk_table_count = 0;
    g_sdk_prefix = NULL;
    g_sdk_prefix_len = 0;
    int64_t len = 0;
    uint8_t *raw = read_file(path, &len);
    buf_put(&g_sdk_bundle, raw, len);
    free(raw);
    const uint8_t *p = g_sdk_bundle.data;
    int64_t pos = 0, cap = 0;
    while (pos < len) {
        int64_t ns = pos;
        while (pos < len && p[pos] != '\n') pos++;
        if (pos >= len) vok_trap("sdk bundle: bad module name");
        int64_t nl = pos - ns;
        pos++;
        int64_t sz = read_dec(p, len, &pos);
        if (sz < 0 || pos + sz > len) vok_trap("sdk bundle: bad module length");
        if (nl == 6 && memcmp(p + ns, "@table", 6) == 0) {
            parse_sdk_table(p + pos, sz);
        } else if (nl == 4 && memcmp(p + ns, "@abi", 4) == 0) {
            parse_sdk_abi(p + pos, sz);
        } else {
            if (g_sdk_count == cap) {
                cap = cap ? cap * 2 : 64;
                g_sdk_mods = (SdkMod *)vok_xrealloc(g_sdk_mods, (size_t)cap * sizeof(SdkMod));
            }
            g_sdk_mods[g_sdk_count].name = (char *)vok_xmalloc((size_t)nl + 1);
            memcpy(g_sdk_mods[g_sdk_count].name, p + ns, (size_t)nl);
            g_sdk_mods[g_sdk_count].name[nl] = '\0';
            g_sdk_mods[g_sdk_count].name_len = nl;
            g_sdk_count++;
        }
        pos += sz;
        if (pos < len && p[pos] == '\n') pos++;
    }
    build_sdk_namespaces();
}

static int64_t read_dec(const uint8_t *p, int64_t end, int64_t *pos) {
    int64_t v = 0;
    int64_t i = *pos;
    if (i >= end || p[i] < '0' || p[i] > '9') return -1;
    while (i < end && p[i] >= '0' && p[i] <= '9') {
        v = v * 10 + (p[i] - '0');
        i++;
    }
    if (i >= end || p[i] != '\n') return -1;
    *pos = i + 1;
    return v;
}

static int64_t run_compile(const uint8_t *req, int64_t req_len, int64_t *ws, int64_t ws_words, uint64_t *out, int64_t out_words) {
    Buf payload = {0};
    buf_put(&payload, req, req_len);
    int64_t sdk_at = 0;
    if (g_sdk_bundle.len > 0) {
        sdk_at = payload.len;
        buf_put(&payload, g_sdk_bundle.data, g_sdk_bundle.len);
    }
    memset(ws, 0, 256 * sizeof(int64_t));
    ws[W_SDK_AT] = sdk_at;
    ws[W_OUTPUT_REQUIRED] = 0;
    uint32_t status = 0;
    int64_t count = vok_compiler_compile(
        (int64_t)(uintptr_t)&status, 0,
        (int64_t)(uintptr_t)payload.data, payload.len,
        (int64_t)(uintptr_t)ws, ws_words,
        (int64_t)(uintptr_t)out, out_words
    );
    free(payload.data);
    if (status != 0) {
        fprintf(stderr, "stage1-host: runtime fault status=%u\n", status);
        exit(2);
    }
    return count;
}

int main(int argc, char **argv) {
    const char *manifest_path = NULL;
    const char *out_path = NULL;
    const char *sdk_manifest = NULL;
    const char *sdk_pin = NULL;
    const char *sdk_bundle_path = NULL;
    const char *runtime_target = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--emit-llvm-package") == 0 && i + 1 < argc) manifest_path = argv[++i];
        else if (strcmp(argv[i], "--emit-runtime-package") == 0 && i + 2 < argc) {
            runtime_target = argv[++i];
            manifest_path = argv[++i];
        }
        else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--sdk-bundle") == 0 && i + 1 < argc) sdk_bundle_path = argv[++i];
        else if (strcmp(argv[i], "--sdk-manifest") == 0 && i + 1 < argc) sdk_manifest = argv[++i];
        else if (strcmp(argv[i], "--sdk-pin") == 0 && i + 1 < argc) sdk_pin = argv[++i];
        else if (!manifest_path && argv[i][0] != '-') manifest_path = argv[i];
    }
    if (!manifest_path || !out_path) {
        fprintf(stderr, "usage: stage1 --emit-llvm-package <manifest.json> -o <out.ll> [--sdk-bundle <file> | --sdk-manifest <sdk/package.json> [--sdk-pin <compiler/sdk.pin>]]\n");
        fprintf(stderr, "       stage1 --emit-runtime-package <target> <manifest.json> -o <out.ll> [sdk options]\n");
        return 1;
    }

    if (sdk_bundle_path) {
        load_sdk_bundle(sdk_bundle_path);
    } else {
        if (sdk_pin) load_sdk_pin(sdk_pin);
        if (sdk_manifest) load_sdk_manifest(sdk_manifest);
    }

    int64_t ws_words = 256LL * 1024 * 1024;  /* 2 GiB virtual (demand-paged) */
    int64_t out_words = 64LL * 1024 * 1024;  /* 512 MiB virtual (demand-paged) */
    int64_t *ws = (int64_t *)vok_xcalloc((size_t)ws_words, sizeof(int64_t));
    uint64_t *out = (uint64_t *)vok_xcalloc((size_t)out_words, sizeof(uint64_t));

    /* Round 1: ask compiler to parse manifest and emit required file list */
    int64_t mf_len = 0;
    uint8_t *mf_raw = read_file(manifest_path, &mf_len);
    char *mf_dir = dirname_dup(manifest_path);

    Buf r1 = {0};
    buf_str(&r1, "VOK-PACKAGE-PATHS-1\n");
    buf_put(&r1, mf_raw, mf_len);
    fprintf(stderr, "stage1-host: round 1 starting (manifest=%lld bytes, sdk=%lld bytes)\n",
            (long long)mf_len, (long long)g_sdk_bundle.len);
    int64_t n1 = run_compile(r1.data, r1.len, ws, ws_words, out, out_words);
    fprintf(stderr, "stage1-host: round 1 returned n=%lld err=%lld\n", (long long)n1, (long long)ws[W_ERROR]);
    if (n1 < 0 || ws[W_ERROR] != 0) {
        fprintf(stderr, "stage1-host: manifest parse failed (n=%lld, err=%lld)\n", (long long)n1, (long long)ws[W_ERROR]);
        if (n1 > 0) { fwrite(out, 1, (size_t)n1, stderr); fputc('\n', stderr); }
        return 1;
    }

    /* Parse VOK-PACKAGE-PATHS-1 reply */
    const uint8_t *resp = (const uint8_t *)out;
    const char *magic = "VOK-PACKAGE-PATHS-1\n";
    int64_t mlen = (int64_t)strlen(magic);
    if (n1 < mlen || memcmp(resp, magic, (size_t)mlen) != 0) {
        fprintf(stderr, "stage1-host: unexpected manifest reply (len=%lld)\n", (long long)n1);
        if (n1 > 0) fwrite(resp, 1, (size_t)(n1 < 512 ? n1 : 512), stderr);
        fputc('\n', stderr);
        return 1;
    }
    int64_t pos = mlen;
    int64_t fcount = read_dec(resp, n1, &pos);
    if (fcount < 0) vok_trap("bad file count");

    Buf paths_buf = {0};
    int64_t *p_offs = (int64_t *)vok_xmalloc((size_t)fcount * sizeof(int64_t));
    int64_t *p_lens = (int64_t *)vok_xmalloc((size_t)fcount * sizeof(int64_t));
    for (int64_t i = 0; i < fcount; i++) {
        int64_t pl = read_dec(resp, n1, &pos);
        if (pl < 0 || pos + pl >= n1) vok_trap("bad path span");
        p_offs[i] = paths_buf.len;
        p_lens[i] = pl;
        buf_put(&paths_buf, resp + pos, pl);
        pos += pl + 1;
    }
    int64_t canon_len = read_dec(resp, n1, &pos);
    if (canon_len < 0 || pos + canon_len > n1) vok_trap("bad canonical manifest");
    const uint8_t *canon_mf = resp + pos;

    /* Build Round 2 VOK-PACKAGE-1 payload (optionally prefixed by VOK-TOOL-1 for runtime package) */
    Buf r2 = {0};
    if (runtime_target) {
        buf_str(&r2, "VOK-TOOL-1\nruntime ");
        buf_str(&r2, runtime_target);
        buf_byte(&r2, '\n');
    }
    buf_str(&r2, "VOK-PACKAGE-1\n");
    buf_num(&r2, canon_len);
    buf_byte(&r2, '\n');
    buf_put(&r2, canon_mf, canon_len);
    buf_byte(&r2, '\n');
    buf_num(&r2, fcount);
    buf_byte(&r2, '\n');
    for (int64_t i = 0; i < fcount; i++) {
        const char *rp = (const char *)(paths_buf.data + p_offs[i]);
        int64_t rl = p_lens[i];
        char *fp = join_dup(mf_dir, rp, rl);
        int64_t fsz = 0;
        uint8_t *fd = read_file(fp, &fsz);
        buf_num(&r2, rl);
        buf_byte(&r2, '\n');
        buf_put(&r2, rp, rl);
        buf_byte(&r2, '\n');
        buf_num(&r2, fsz);
        buf_byte(&r2, '\n');
        buf_put(&r2, fd, fsz);
        buf_byte(&r2, '\n');
        free(fd); free(fp);
    }

    fprintf(stderr, "stage1-host: round 2 starting (%lld files, payload=%lld bytes)\n",
            (long long)fcount, (long long)r2.len);
    int64_t n2 = run_compile(r2.data, r2.len, ws, ws_words, out, out_words);
    fprintf(stderr, "stage1-host: round 2 returned n=%lld err=%lld\n", (long long)n2, (long long)ws[W_ERROR]);
    if (n2 < 0 || ws[W_ERROR] != 0) {
        int64_t show = n2 < 0 ? -n2 : n2;
        fprintf(stderr, "stage1-host: compile failed (n=%lld, err=%lld)\n", (long long)n2, (long long)ws[W_ERROR]);
        if (show > 0) { fwrite(out, 1, (size_t)show, stderr); fputc('\n', stderr); }
        return 1;
    }

    FILE *of = fopen(out_path, "wb");
    if (!of) { fprintf(stderr, "stage1-host: cannot write %s\n", out_path); return 1; }
    fwrite(out, 1, (size_t)n2, of);
    fclose(of);
    fprintf(stderr, "stage1-host: emitted %s (%lld bytes)\n", out_path, (long long)n2);
    return 0;
}
