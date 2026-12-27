/* SPDX-FileCopyrightText: 2026 Giz Inc. */
/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Vok Stage-0 Bootstrap Transpiler (pure C99, zero external dependencies).
 *
 * Compiles the closed Vok compiler subset used in compiler/package.json into a
 * single readable C99 source file (stage1.c). stage1.c links with host.c and
 * rt.h to form a native Stage-1 compiler, which then compiles compiler/ and
 * runtime/compiler.json into LLVM IR to reach the Stage-2/Stage-3 fixed point.
 *
 * Scope (deliberately minimal — only what compiler/ actually uses):
 *   - Modules, import { a, b as c } from "mod", export { a } from "mod"
 *   - Primitive types: void, bool, i64, u64, i32, u8, f64, bytes, string
 *   - Slice views: View<i64>, MutableView<i64>, View<u64>, MutableView<u64>
 *   - Plain value records: type Name = { f: T; ... };
 *   - Copy-on-write Vec<T> monomorphizations
 *   - Functions with optional default args and `mut T` pass-by-reference params
 *   - Control flow: if/else, while, for-of-range, for-of, C-style for, switch
 *   - Intrinsics: wrappingAdd/Sub/Mul, _read_u64, casts, .length/.push/.slice
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void die(const char *msg) {
    fprintf(stderr, "stage0: %s\n", msg);
    exit(1);
}

static void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static void *xcalloc(size_t c, size_t n) {
    void *p = calloc(c ? c : 1, n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static void *xrealloc(void *p, size_t n) {
    void *q = realloc(p, n ? n : 1);
    if (!q) die("out of memory");
    return q;
}

static char *xstrdup(const char *s) {
    size_t n = strlen(s);
    char *p = (char *)xmalloc(n + 1);
    memcpy(p, s, n + 1);
    return p;
}

static char *xstrndup(const char *s, size_t n) {
    char *p = (char *)xmalloc(n + 1);
    memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

static char *read_entire_file(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "stage0: cannot open %s\n", path);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) die("ftell failed");
    char *buf = (char *)xmalloc((size_t)sz + 1);
    size_t got = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[got] = '\0';
    if (out_len) *out_len = got;
    return buf;
}

static char *dirname_of(const char *path) {
    const char *sl = strrchr(path, '/');
    if (!sl) return xstrdup(".");
    if (sl == path) return xstrdup("/");
    return xstrndup(path, (size_t)(sl - path));
}

static char *join_path(const char *dir, const char *rel) {
    size_t a = strlen(dir), b = strlen(rel);
    char *p = (char *)xmalloc(a + b + 2);
    memcpy(p, dir, a);
    p[a] = '/';
    memcpy(p + a + 1, rel, b + 1);
    return p;
}

/* --- Dynamic string buffer --- */
typedef struct {
    char *data;
    size_t len;
    size_t cap;
} SB;

static void sb_reserve(SB *sb, size_t need) {
    if (sb->len + need + 1 <= sb->cap) return;
    size_t nc = sb->cap ? sb->cap * 2 : 1024;
    while (nc < sb->len + need + 1) nc *= 2;
    sb->data = (char *)xrealloc(sb->data, nc);
    sb->cap = nc;
}

static void sb_puts(SB *sb, const char *s) {
    size_t n = strlen(s);
    sb_reserve(sb, n);
    memcpy(sb->data + sb->len, s, n);
    sb->len += n;
    sb->data[sb->len] = '\0';
}

static void sb_putn(SB *sb, const char *s, size_t n) {
    sb_reserve(sb, n);
    memcpy(sb->data + sb->len, s, n);
    sb->len += n;
    sb->data[sb->len] = '\0';
}

static void sb_putc(SB *sb, char c) {
    sb_reserve(sb, 1);
    sb->data[sb->len++] = c;
    sb->data[sb->len] = '\0';
}

#include <stdarg.h>
static void sb_printf(SB *sb, const char *fmt, ...) {
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need < 0) { va_end(ap2); die("vsnprintf failed"); }
    sb_reserve(sb, (size_t)need);
    vsnprintf(sb->data + sb->len, (size_t)need + 1, fmt, ap2);
    va_end(ap2);
    sb->len += (size_t)need;
}

/* --- Minimal JSON manifest reader (for compiler/package.json) --- */
typedef struct {
    char *name;
    char *path;
} ModSpec;

typedef struct {
    ModSpec *items;
    int count;
    int cap;
    int entry_idx;
} Manifest;

static void json_skip_ws(const char **p) {
    while (**p && (**p == ' ' || **p == '\t' || **p == '\r' || **p == '\n')) (*p)++;
}

static char *json_parse_str(const char **p) {
    json_skip_ws(p);
    if (**p != '"') die("manifest: expected string");
    (*p)++;
    SB sb = {0};
    while (**p && **p != '"') {
        if (**p == '\\') {
            (*p)++;
            char c = *(*p)++;
            if (c == 'n') sb_putc(&sb, '\n');
            else if (c == 't') sb_putc(&sb, '\t');
            else if (c == 'r') sb_putc(&sb, '\r');
            else sb_putc(&sb, c);
        } else {
            sb_putc(&sb, *(*p)++);
        }
    }
    if (**p != '"') die("manifest: unterminated string");
    (*p)++;
    return sb.data ? sb.data : xstrdup("");
}

static void json_skip_value(const char **p) {
    json_skip_ws(p);
    char c = **p;
    if (c == '"') { free(json_parse_str(p)); return; }
    if (c == '{') {
        (*p)++;
        json_skip_ws(p);
        if (**p == '}') { (*p)++; return; }
        for (;;) {
            free(json_parse_str(p));
            json_skip_ws(p);
            if (**p != ':') die("manifest: expected ':'");
            (*p)++;
            json_skip_value(p);
            json_skip_ws(p);
            if (**p == ',') { (*p)++; continue; }
            if (**p == '}') { (*p)++; return; }
            die("manifest: bad object");
        }
    }
    if (c == '[') {
        (*p)++;
        json_skip_ws(p);
        if (**p == ']') { (*p)++; return; }
        for (;;) {
            json_skip_value(p);
            json_skip_ws(p);
            if (**p == ',') { (*p)++; continue; }
            if (**p == ']') { (*p)++; return; }
            die("manifest: bad array");
        }
    }
    while (**p && !strchr(",}] \t\r\n", **p)) (*p)++;
}

static char *json_extract_path(const char **p) {
    json_skip_ws(p);
    if (**p != '{') die("manifest: expected module object");
    (*p)++;
    char *path = NULL;
    json_skip_ws(p);
    if (**p != '}') {
        for (;;) {
            char *k = json_parse_str(p);
            json_skip_ws(p);
            if (**p != ':') die("manifest: expected ':'");
            (*p)++;
            if (strcmp(k, "path") == 0) path = json_parse_str(p);
            else json_skip_value(p);
            free(k);
            json_skip_ws(p);
            if (**p == ',') { (*p)++; continue; }
            if (**p == '}') break;
            die("manifest: bad module object");
        }
    }
    (*p)++;
    return path;
}

static void manifest_add(Manifest *m, const char *name, const char *path) {
    if (m->count == m->cap) {
        m->cap = m->cap ? m->cap * 2 : 64;
        m->items = (ModSpec *)xrealloc(m->items, (size_t)m->cap * sizeof(ModSpec));
    }
    m->items[m->count].name = xstrdup(name);
    m->items[m->count].path = xstrdup(path);
    m->count++;
}

static Manifest load_manifest(const char *path) {
    Manifest m = {0};
    m.entry_idx = -1;
    char *text = read_entire_file(path, NULL);
    const char *p = text;
    char *entry_path = NULL;
    json_skip_ws(&p);
    if (*p != '{') die("manifest: expected root object");
    p++;
    json_skip_ws(&p);
    if (*p != '}') {
        for (;;) {
            char *k = json_parse_str(&p);
            json_skip_ws(&p);
            if (*p != ':') die("manifest: expected ':'");
            p++;
            if (strcmp(k, "vok") == 0) {
                json_skip_ws(&p);
                if (*p != '{') die("manifest: expected vok object");
                p++;
                json_skip_ws(&p);
                if (*p != '}') {
                    for (;;) {
                        char *vk = json_parse_str(&p);
                        json_skip_ws(&p);
                        if (*p != ':') die("manifest: expected ':'");
                        p++;
                        if (strcmp(vk, "entry") == 0) {
                            entry_path = json_extract_path(&p);
                        } else if (strcmp(vk, "modules") == 0) {
                            json_skip_ws(&p);
                            if (*p != '{') die("manifest: expected modules object");
                            p++;
                            json_skip_ws(&p);
                            if (*p != '}') {
                                for (;;) {
                                    char *mn = json_parse_str(&p);
                                    json_skip_ws(&p);
                                    if (*p != ':') die("manifest: expected ':'");
                                    p++;
                                    char *mp = json_extract_path(&p);
                                    if (!mp) die("manifest: module missing path");
                                    manifest_add(&m, mn, mp);
                                    free(mn); free(mp);
                                    json_skip_ws(&p);
                                    if (*p == ',') { p++; continue; }
                                    if (*p == '}') break;
                                    die("manifest: bad modules");
                                }
                            }
                            p++;
                        } else {
                            json_skip_value(&p);
                        }
                        free(vk);
                        json_skip_ws(&p);
                        if (*p == ',') { p++; continue; }
                        if (*p == '}') break;
                        die("manifest: bad vok");
                    }
                }
                p++;
            } else {
                json_skip_value(&p);
            }
            free(k);
            json_skip_ws(&p);
            if (*p == ',') { p++; continue; }
            if (*p == '}') break;
            die("manifest: bad root");
        }
    }
    if (!entry_path) die("manifest: missing vok.entry.path");
    m.entry_idx = m.count;
    manifest_add(&m, "__entry__", entry_path);
    free(entry_path);
    free(text);
    return m;
}

/* --- Lexer --- */
typedef enum {
    TK_EOF = 0,
    TK_IDENT,
    TK_INT,       /* signed integer literal (i64) */
    TK_UINT,      /* integer literal with 'u' suffix (u64) */
    TK_FLOAT,
    TK_BYTES,     /* b"..." */
    TK_STR,       /* "..." */
    TK_LPAREN, TK_RPAREN,
    TK_LBRACE, TK_RBRACE,
    TK_LBRACK, TK_RBRACK,
    TK_SEMI, TK_COMMA, TK_DOT, TK_COLON, TK_QMARK,
    TK_PLUS, TK_MINUS, TK_STAR, TK_SLASH, TK_PERCENT,
    TK_EQ, TK_EQ3, TK_NEQ3, TK_EQ2, TK_NEQ,
    TK_LT, TK_LE, TK_GT, TK_GE,
    TK_AMP, TK_PIPE, TK_CARET, TK_TILDE, TK_BANG,
    TK_AND, TK_OR,
    TK_SHL, TK_SHR, TK_USHR,
    TK_PLUSEQ, TK_MINUSEQ, TK_STAREQ, TK_SLASHEQ, TK_PCTEQ,
    TK_AMPEQ, TK_PIPEEQ, TK_CARETEQ, TK_SHLEQ, TK_SHREQ, TK_USHREQ,
    TK_ARROW, TK_QMARK2, TK_DOT3
} TokKind;

typedef struct {
    TokKind kind;
    const char *text;   /* pointer into decoded/source storage */
    size_t len;
    uint64_t uval;
    int line;
    int col;
} Tok;

typedef struct {
    Tok *toks;
    int count;
    int cap;
    const char *file;
} Lexed;

static void push_tok(Lexed *lx, Tok t) {
    if (lx->count == lx->cap) {
        lx->cap = lx->cap ? lx->cap * 2 : 1024;
        lx->toks = (Tok *)xrealloc(lx->toks, (size_t)lx->cap * sizeof(Tok));
    }
    lx->toks[lx->count++] = t;
}

static int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static uint64_t parse_uint_base(const char *s, size_t n, int base) {
    uint64_t v = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '_') continue;
        int d = hex_val(s[i]);
        if (d < 0 || d >= base) return v;
        v = v * (uint64_t)base + (uint64_t)d;
    }
    return v;
}

static char *decode_quoted(const char *src, size_t *pos, size_t len, size_t *out_len, int line, const char *file, char quote) {
    size_t p = *pos;
    SB sb = {0};
    while (p < len && src[p] != quote) {
        if (src[p] == '\\') {
            p++;
            if (p >= len) { fprintf(stderr, "%s:%d: unterminated escape\n", file, line); exit(1); }
            char c = src[p++];
            if (c == 'n') sb_putc(&sb, '\n');
            else if (c == 'r') sb_putc(&sb, '\r');
            else if (c == 't') sb_putc(&sb, '\t');
            else if (c == '0') sb_putc(&sb, '\0');
            else if (c == '\\') sb_putc(&sb, '\\');
            else if (c == '"') sb_putc(&sb, '"');
            else if (c == '\'') sb_putc(&sb, '\'');
            else if (c == 'x' && p + 1 < len) {
                int h1 = hex_val(src[p]), h2 = hex_val(src[p+1]);
                if (h1 >= 0 && h2 >= 0) { sb_putc(&sb, (char)((h1 << 4) | h2)); p += 2; }
                else sb_putc(&sb, c);
            } else if (c == 'u' && p < len && src[p] == '{') {
                p++;
                uint32_t cp = 0;
                while (p < len && src[p] != '}') {
                    int h = hex_val(src[p++]);
                    if (h >= 0) cp = (cp << 4) | (uint32_t)h;
                }
                if (p < len && src[p] == '}') p++;
                if (cp < 0x80) sb_putc(&sb, (char)cp);
                else if (cp < 0x800) {
                    sb_putc(&sb, (char)(0xC0 | (cp >> 6)));
                    sb_putc(&sb, (char)(0x80 | (cp & 0x3F)));
                } else if (cp < 0x10000) {
                    sb_putc(&sb, (char)(0xE0 | (cp >> 12)));
                    sb_putc(&sb, (char)(0x80 | ((cp >> 6) & 0x3F)));
                    sb_putc(&sb, (char)(0x80 | (cp & 0x3F)));
                } else {
                    sb_putc(&sb, (char)(0xF0 | (cp >> 18)));
                    sb_putc(&sb, (char)(0x80 | ((cp >> 12) & 0x3F)));
                    sb_putc(&sb, (char)(0x80 | ((cp >> 6) & 0x3F)));
                    sb_putc(&sb, (char)(0x80 | (cp & 0x3F)));
                }
            } else if (c == 'u' && p + 3 < len) {
                uint32_t cp = 0;
                for (int k = 0; k < 4; k++) cp = (cp << 4) | (uint32_t)hex_val(src[p+k]);
                p += 4;
                if (cp < 0x80) sb_putc(&sb, (char)cp);
                else if (cp < 0x800) {
                    sb_putc(&sb, (char)(0xC0 | (cp >> 6)));
                    sb_putc(&sb, (char)(0x80 | (cp & 0x3F)));
                } else {
                    sb_putc(&sb, (char)(0xE0 | (cp >> 12)));
                    sb_putc(&sb, (char)(0x80 | ((cp >> 6) & 0x3F)));
                    sb_putc(&sb, (char)(0x80 | (cp & 0x3F)));
                }
            } else {
                sb_putc(&sb, c);
            }
        } else {
            sb_putc(&sb, src[p++]);
        }
    }
    if (p >= len || src[p] != quote) {
        fprintf(stderr, "%s:%d: unterminated literal\n", file, line);
        exit(1);
    }
    *pos = p + 1;
    *out_len = sb.len;
    return sb.data ? sb.data : xstrdup("");
}

static Lexed lex_file(const char *file, const char *src, size_t len) {
    Lexed lx = {0};
    lx.file = xstrdup(file);
    size_t p = 0;
    int line = 1, col = 1;
    while (p < len) {
        char c = src[p];
        if (c == ' ' || c == '\t' || c == '\r') { p++; col++; continue; }
        if (c == '\n') { p++; line++; col = 1; continue; }
        if (c == '/' && p + 1 < len && src[p+1] == '/') {
            p += 2;
            while (p < len && src[p] != '\n') p++;
            continue;
        }
        if (c == '/' && p + 1 < len && src[p+1] == '*') {
            p += 2; col += 2;
            while (p + 1 < len && !(src[p] == '*' && src[p+1] == '/')) {
                if (src[p] == '\n') { line++; col = 1; } else col++;
                p++;
            }
            if (p + 1 < len) { p += 2; col += 2; }
            continue;
        }
        Tok t = {0};
        t.line = line; t.col = col;
        /* b"..." bytes literal */
        if (c == 'b' && p + 1 < len && src[p+1] == '"') {
            p += 2; col += 2;
            size_t dl = 0;
            char *d = decode_quoted(src, &p, len, &dl, line, file, '"');
            t.kind = TK_BYTES; t.text = d; t.len = dl;
            push_tok(&lx, t);
            continue;
        }
        if (c == '"' || c == '\'') {
            p++; col++;
            size_t dl = 0;
            char *d = decode_quoted(src, &p, len, &dl, line, file, c);
            t.kind = TK_STR; t.text = d; t.len = dl;
            push_tok(&lx, t);
            continue;
        }
        /* Minimal template literal support: desugar `...${expr}...` into concat tokens */
        if (c == '`') {
            p++; col++;
            bool first_part = true;
            for (;;) {
                SB lit = {0};
                while (p < len && src[p] != '`' && !(src[p] == '$' && p + 1 < len && src[p+1] == '{')) {
                    if (src[p] == '\\' && p + 1 < len) {
                        p++;
                        char ec = src[p++];
                        if (ec == 'n') sb_putc(&lit, '\n');
                        else if (ec == 't') sb_putc(&lit, '\t');
                        else if (ec == 'r') sb_putc(&lit, '\r');
                        else sb_putc(&lit, ec);
                    } else {
                        if (src[p] == '\n') line++;
                        sb_putc(&lit, src[p++]);
                    }
                }
                if (first_part || lit.len > 0) {
                    if (!first_part) { Tok pl = {0}; pl.kind = TK_PLUS; pl.line = line; pl.col = col; push_tok(&lx, pl); }
                    Tok lt = {0}; lt.kind = TK_BYTES; lt.line = line; lt.col = col;
                    lt.text = lit.data ? lit.data : xstrdup(""); lt.len = lit.len;
                    push_tok(&lx, lt);
                    first_part = false;
                } else {
                    free(lit.data);
                }
                if (p < len && src[p] == '`') { p++; break; }
                if (p + 1 < len && src[p] == '$' && src[p+1] == '{') {
                    p += 2;
                    Tok pl = {0}; pl.kind = TK_PLUS; pl.line = line; pl.col = col; push_tok(&lx, pl);
                    Tok fn = {0}; fn.kind = TK_IDENT; fn.text = "string"; fn.len = 6; fn.line = line; fn.col = col; push_tok(&lx, fn);
                    Tok lp = {0}; lp.kind = TK_LPAREN; lp.line = line; lp.col = col; push_tok(&lx, lp);
                    /* Re-lex balanced expression until matching '}' */
                    int depth = 1;
                    size_t es = p;
                    while (p < len && depth > 0) {
                        if (src[p] == '{') depth++;
                        else if (src[p] == '}') { depth--; if (depth == 0) break; }
                        p++;
                    }
                    Lexed sub = lex_file(file, src + es, p - es);
                    for (int si = 0; si < sub.count - 1; si++) push_tok(&lx, sub.toks[si]);
                    free(sub.toks);
                    if (p < len && src[p] == '}') p++;
                    Tok rp = {0}; rp.kind = TK_RPAREN; rp.line = line; rp.col = col; push_tok(&lx, rp);
                } else {
                    break;
                }
            }
            continue;
        }
        if (isdigit((unsigned char)c)) {
            size_t start = p;
            int base = 10;
            if (c == '0' && p + 1 < len && (src[p+1] == 'x' || src[p+1] == 'X')) {
                base = 16; p += 2; start = p;
                while (p < len && (isxdigit((unsigned char)src[p]) || src[p] == '_')) p++;
            } else if (c == '0' && p + 1 < len && (src[p+1] == 'b' || src[p+1] == 'B')) {
                base = 2; p += 2; start = p;
                while (p < len && (src[p] == '0' || src[p] == '1' || src[p] == '_')) p++;
            } else {
                while (p < len && (isdigit((unsigned char)src[p]) || src[p] == '_')) p++;
                if (p < len && src[p] == '.' && p + 1 < len && isdigit((unsigned char)src[p+1])) {
                    p++;
                    while (p < len && isdigit((unsigned char)src[p])) p++;
                    if (p < len && (src[p] == 'e' || src[p] == 'E')) {
                        p++;
                        if (p < len && (src[p] == '+' || src[p] == '-')) p++;
                        while (p < len && isdigit((unsigned char)src[p])) p++;
                    }
                    t.kind = TK_FLOAT;
                    t.text = xstrndup(src + start, p - start);
                    t.len = p - start;
                    push_tok(&lx, t);
                    continue;
                }
            }
            size_t nlen = p - start;
            bool is_u = false;
            if (p < len && src[p] == 'u') { is_u = true; p++; }
            t.kind = is_u ? TK_UINT : TK_INT;
            t.uval = parse_uint_base(src + start, nlen, base);
            t.text = xstrndup(src + start, nlen);
            t.len = nlen;
            push_tok(&lx, t);
            continue;
        }
        if (isalpha((unsigned char)c) || c == '_' || c == '$') {
            size_t start = p;
            while (p < len && (isalnum((unsigned char)src[p]) || src[p] == '_' || src[p] == '$')) p++;
            t.kind = TK_IDENT;
            t.text = src + start;
            t.len = p - start;
            col += (int)(p - start);
            push_tok(&lx, t);
            continue;
        }
        /* Multi-char operators */
        const char *s = src + p;
        size_t rem = len - p;
        #define MATCH3(str, k) if (rem >= 3 && s[0]==str[0] && s[1]==str[1] && s[2]==str[2]) { t.kind=k; p+=3; col+=3; push_tok(&lx,t); continue; }
        #define MATCH4(str, k) if (rem >= 4 && s[0]==str[0] && s[1]==str[1] && s[2]==str[2] && s[3]==str[3]) { t.kind=k; p+=4; col+=4; push_tok(&lx,t); continue; }
        #define MATCH2(str, k) if (rem >= 2 && s[0]==str[0] && s[1]==str[1]) { t.kind=k; p+=2; col+=2; push_tok(&lx,t); continue; }
        MATCH4(">>>=", TK_USHREQ)
        MATCH3("===", TK_EQ3) MATCH3("!==", TK_NEQ3) MATCH3(">>>", TK_USHR)
        MATCH3("<<=", TK_SHLEQ) MATCH3(">>=", TK_SHREQ) MATCH3("...", TK_DOT3)
        MATCH2("==", TK_EQ2) MATCH2("!=", TK_NEQ) MATCH2("<=", TK_LE) MATCH2(">=", TK_GE)
        MATCH2("&&", TK_AND) MATCH2("||", TK_OR) MATCH2("<<", TK_SHL) MATCH2(">>", TK_SHR)
        MATCH2("+=", TK_PLUSEQ) MATCH2("-=", TK_MINUSEQ) MATCH2("*=", TK_STAREQ) MATCH2("/=", TK_SLASHEQ)
        MATCH2("%=", TK_PCTEQ) MATCH2("&=", TK_AMPEQ) MATCH2("|=", TK_PIPEEQ) MATCH2("^=", TK_CARETEQ)
        MATCH2("=>", TK_ARROW) MATCH2("??", TK_QMARK2)
        p++; col++;
        switch (c) {
            case '(': t.kind = TK_LPAREN; break;
            case ')': t.kind = TK_RPAREN; break;
            case '{': t.kind = TK_LBRACE; break;
            case '}': t.kind = TK_RBRACE; break;
            case '[': t.kind = TK_LBRACK; break;
            case ']': t.kind = TK_RBRACK; break;
            case ';': t.kind = TK_SEMI; break;
            case ',': t.kind = TK_COMMA; break;
            case '.': t.kind = TK_DOT; break;
            case ':': t.kind = TK_COLON; break;
            case '?': t.kind = TK_QMARK; break;
            case '+': t.kind = TK_PLUS; break;
            case '-': t.kind = TK_MINUS; break;
            case '*': t.kind = TK_STAR; break;
            case '/': t.kind = TK_SLASH; break;
            case '%': t.kind = TK_PERCENT; break;
            case '=': t.kind = TK_EQ; break;
            case '<': t.kind = TK_LT; break;
            case '>': t.kind = TK_GT; break;
            case '&': t.kind = TK_AMP; break;
            case '|': t.kind = TK_PIPE; break;
            case '^': t.kind = TK_CARET; break;
            case '~': t.kind = TK_TILDE; break;
            case '!': t.kind = TK_BANG; break;
            default:
                fprintf(stderr, "%s:%d:%d: unexpected char '%c' (0x%02x)\n", file, line, col, c, (unsigned char)c);
                exit(1);
        }
        push_tok(&lx, t);
    }
    Tok eof = {0}; eof.kind = TK_EOF; eof.line = line; eof.col = col;
    push_tok(&lx, eof);
    return lx;
}

/* --- Types --- */
typedef enum {
    TY_UNKNOWN = 0,
    TY_VOID,
    TY_BOOL,
    TY_I64,
    TY_U64,
    TY_I32,
    TY_U8,
    TY_F64,
    TY_BYTES,       /* bytes and string */
    TY_VIEW_I64,
    TY_MVIEW_I64,
    TY_VIEW_U64,
    TY_MVIEW_U64,
    TY_VEC,         /* sub = element type id */
    TY_OPTION,      /* sub = element type id */
    TY_STRUCT       /* sub = struct id */
} TypeKind;

typedef struct {
    TypeKind kind;
    int sub;        /* struct id or element TypeId */
    char *c_name;   /* cached C type name */
    bool emitted;
} TypeRec;

static TypeRec *g_types = NULL;
static int g_type_count = 0, g_type_cap = 0;

static int get_type(TypeKind kind, int sub) {
    for (int i = 0; i < g_type_count; i++) {
        if (g_types[i].kind == kind && g_types[i].sub == sub) return i;
    }
    if (g_type_count == g_type_cap) {
        g_type_cap = g_type_cap ? g_type_cap * 2 : 128;
        g_types = (TypeRec *)xrealloc(g_types, (size_t)g_type_cap * sizeof(TypeRec));
    }
    int id = g_type_count++;
    g_types[id].kind = kind;
    g_types[id].sub = sub;
    g_types[id].c_name = NULL;
    g_types[id].emitted = false;
    return id;
}

static int T_UNKNOWN, T_VOID, T_BOOL, T_I64, T_U64, T_I32, T_U8, T_F64, T_BYTES;
static int T_VIEW_I64, T_MVIEW_I64, T_VIEW_U64, T_MVIEW_U64;

static void init_builtin_types(void) {
    T_UNKNOWN   = get_type(TY_UNKNOWN, 0);
    T_VOID      = get_type(TY_VOID, 0);
    T_BOOL      = get_type(TY_BOOL, 0);
    T_I64       = get_type(TY_I64, 0);
    T_U64       = get_type(TY_U64, 0);
    T_I32       = get_type(TY_I32, 0);
    T_U8        = get_type(TY_U8, 0);
    T_F64       = get_type(TY_F64, 0);
    T_BYTES     = get_type(TY_BYTES, 0);
    T_VIEW_I64  = get_type(TY_VIEW_I64, 0);
    T_MVIEW_I64 = get_type(TY_MVIEW_I64, 0);
    T_VIEW_U64  = get_type(TY_VIEW_U64, 0);
    T_MVIEW_U64 = get_type(TY_MVIEW_U64, 0);
}

static const char *type_c_name(int tid) {
    if (tid < 0 || tid >= g_type_count) return "int64_t";
    TypeRec *t = &g_types[tid];
    if (t->c_name) return t->c_name;
    char buf[128];
    switch (t->kind) {
        case TY_VOID:      strcpy(buf, "void"); break;
        case TY_BOOL:      strcpy(buf, "bool"); break;
        case TY_I64:       strcpy(buf, "int64_t"); break;
        case TY_U64:       strcpy(buf, "uint64_t"); break;
        case TY_I32:       strcpy(buf, "int32_t"); break;
        case TY_U8:        strcpy(buf, "uint8_t"); break;
        case TY_F64:       strcpy(buf, "double"); break;
        case TY_BYTES:     strcpy(buf, "vok_bytes"); break;
        case TY_VIEW_I64:  strcpy(buf, "vok_view_i64"); break;
        case TY_MVIEW_I64: strcpy(buf, "vok_mview_i64"); break;
        case TY_VIEW_U64:  strcpy(buf, "vok_view_u64"); break;
        case TY_MVIEW_U64: strcpy(buf, "vok_mview_u64"); break;
        case TY_STRUCT:    snprintf(buf, sizeof(buf), "S_%d", t->sub); break;
        case TY_VEC:       snprintf(buf, sizeof(buf), "vok_vec_t%d", t->sub); break;
        case TY_OPTION:    snprintf(buf, sizeof(buf), "vok_opt_t%d", t->sub); break;
        default:           strcpy(buf, "int64_t"); break;
    }
    t->c_name = xstrdup(buf);
    return t->c_name;
}

static bool type_is_cow(int tid) {
    if (tid < 0 || tid >= g_type_count) return false;
    TypeKind k = g_types[tid].kind;
    return k == TY_BYTES || k == TY_VEC;
}

/* --- AST --- */
typedef enum {
    NK_NONE = 0,
    NK_TYPE_NAME,      /* parsed type ref (unresolved name or generic) */
    NK_INT, NK_UINT, NK_FLOAT, NK_BOOL, NK_BYTES, NK_STR,
    NK_IDENT,
    NK_UNARY, NK_BINARY, NK_TERNARY,
    NK_CALL, NK_INDEX, NK_FIELD,
    NK_ARRAY, NK_SPREAD, NK_RECORD, NK_REC_FIELD, NK_REC_SPREAD,
    /* statements */
    NK_BLOCK, NK_VAR, NK_ASSIGN, NK_EXPR_STMT,
    NK_IF, NK_WHILE, NK_FOR, NK_FOR_OF, NK_FOR_RANGE,
    NK_SWITCH, NK_CASE,
    NK_RETURN, NK_BREAK, NK_CONTINUE,
    NK_UNWRAP, NK_UNDEFINED,
    /* decls */
    NK_FN, NK_PARAM, NK_TYPEDEF, NK_IMPORT, NK_REEXPORT, NK_DECLARE, NK_LOCAL_ARROW
} NodeKind;

typedef struct Node Node;
typedef struct NodeList {
    Node **items;
    int count;
    int cap;
} NodeList;

static void nl_push(NodeList *nl, Node *n) {
    if (nl->count == nl->cap) {
        nl->cap = nl->cap ? nl->cap * 2 : 8;
        nl->items = (Node **)xrealloc(nl->items, (size_t)nl->cap * sizeof(Node *));
    }
    nl->items[nl->count++] = n;
}

struct Node {
    NodeKind kind;
    int line, col;
    char *name;         /* ident / op / field / type name */
    size_t slen;        /* byte length for NK_BYTES/NK_STR */
    uint64_t uval;
    bool flag;          /* export / is_let / is_mut / is_default_case */
    int tid;            /* resolved TypeId (filled in type pass) */
    Node *a, *b, *c, *d;
    NodeList list;
    NodeList list2;
};

static Node *new_node(NodeKind k, Tok t) {
    Node *n = (Node *)xcalloc(1, sizeof(Node));
    n->kind = k;
    n->line = t.line;
    n->col = t.col;
    return n;
}

/* --- Parser --- */
typedef struct {
    Lexed *lx;
    int pos;
} Parser;

static Tok *peek(Parser *pr, int off) {
    int i = pr->pos + off;
    if (i < 0) i = 0;
    if (i >= pr->lx->count) i = pr->lx->count - 1;
    return &pr->lx->toks[i];
}

static Tok *advance(Parser *pr) {
    Tok *t = peek(pr, 0);
    if (pr->pos < pr->lx->count - 1) pr->pos++;
    return t;
}

static bool tok_is_kw(Tok *t, const char *kw) {
    return t->kind == TK_IDENT && strlen(kw) == t->len && memcmp(t->text, kw, t->len) == 0;
}

static bool accept_tok(Parser *pr, TokKind k) {
    if (peek(pr, 0)->kind == k) { advance(pr); return true; }
    return false;
}

static bool accept_kw(Parser *pr, const char *kw) {
    if (tok_is_kw(peek(pr, 0), kw)) { advance(pr); return true; }
    return false;
}

static void expect_tok(Parser *pr, TokKind k, const char *what) {
    Tok *t = peek(pr, 0);
    if (t->kind != k) {
        fprintf(stderr, "%s:%d:%d: expected %s (got kind=%d '%.*s')\n",
                pr->lx->file, t->line, t->col, what, (int)t->kind, (int)t->len, t->text ? t->text : "");
        exit(1);
    }
    advance(pr);
}

static char *tok_dup(Tok *t) {
    return t->text ? xstrndup(t->text, t->len) : xstrdup("");
}

static void expect_gt(Parser *pr) {
    Tok *t = peek(pr, 0);
    if (t->kind == TK_GT) { advance(pr); return; }
    if (t->kind == TK_SHR || t->kind == TK_USHR || t->kind == TK_GE) {
        /* Split '>>', '>>>', or '>=' for nested generics or `Vec<i64>= ...` */
        TokKind rest = (t->kind == TK_USHR) ? TK_SHR : (t->kind == TK_GE ? TK_EQ : TK_GT);
        t->kind = TK_GT;
        Tok extra = *t;
        extra.kind = rest;
        extra.col++;
        if (pr->lx->count == pr->lx->cap) {
            pr->lx->cap = pr->lx->cap ? pr->lx->cap * 2 : 1024;
            pr->lx->toks = (Tok *)xrealloc(pr->lx->toks, (size_t)pr->lx->cap * sizeof(Tok));
        }
        memmove(&pr->lx->toks[pr->pos + 1], &pr->lx->toks[pr->pos],
                (size_t)(pr->lx->count - pr->pos) * sizeof(Tok));
        pr->lx->toks[pr->pos + 1] = extra;
        pr->lx->count++;
        advance(pr);
        return;
    }
    fprintf(stderr, "%s:%d:%d: expected '>' (got kind=%d '%.*s')\n",
            pr->lx->file, t->line, t->col, (int)t->kind, (int)t->len, t->text ? t->text : "");
    exit(1);
}

static Node *parse_type(Parser *pr) {
    Tok *t = peek(pr, 0);
    bool is_mut = accept_kw(pr, "mut");
    t = peek(pr, 0);
    if (t->kind == TK_LBRACE) {
        /* Inline anonymous record type: { f: T; ... } */
        advance(pr);
        Node *n = new_node(NK_TYPE_NAME, *t);
        n->name = xstrdup("__anon_struct");
        n->flag = is_mut;
        while (peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) {
            if (accept_tok(pr, TK_SEMI)) continue;
            Tok *fk = peek(pr, 0);
            Node *f = new_node(NK_PARAM, *fk);
            f->name = tok_dup(advance(pr));
            expect_tok(pr, TK_COLON, "':'");
            f->a = parse_type(pr);
            nl_push(&n->list, f);
            if (!accept_tok(pr, TK_SEMI)) accept_tok(pr, TK_COMMA);
        }
        expect_tok(pr, TK_RBRACE, "'}'");
        return n;
    }
    if (t->kind != TK_IDENT) {
        fprintf(stderr, "%s:%d:%d: expected type name\n", pr->lx->file, t->line, t->col);
        exit(1);
    }
    Node *n = new_node(NK_TYPE_NAME, *t);
    n->name = tok_dup(advance(pr));
    n->flag = is_mut;
    if (accept_tok(pr, TK_LT)) {
        n->a = parse_type(pr);
        while (accept_tok(pr, TK_COMMA)) parse_type(pr); /* discard extra args if any */
        expect_gt(pr);
    }
    /* Handle trailing array shorthand T[] just in case */
    while (accept_tok(pr, TK_LBRACK)) {
        expect_tok(pr, TK_RBRACK, "']'");
        Node *v = new_node(NK_TYPE_NAME, *t);
        v->name = xstrdup("Vec");
        v->a = n;
        v->flag = is_mut;
        n = v;
    }
    return n;
}

static Node *parse_expr(Parser *pr);
static Node *parse_stmt(Parser *pr);

static Node *parse_primary(Parser *pr) {
    Tok *t = peek(pr, 0);
    if (t->kind == TK_INT) {
        advance(pr);
        Node *n = new_node(NK_INT, *t);
        n->uval = t->uval;
        return n;
    }
    if (t->kind == TK_UINT) {
        advance(pr);
        Node *n = new_node(NK_UINT, *t);
        n->uval = t->uval;
        return n;
    }
    if (t->kind == TK_FLOAT) {
        advance(pr);
        Node *n = new_node(NK_FLOAT, *t);
        n->name = tok_dup(t);
        return n;
    }
    if (t->kind == TK_BYTES) {
        advance(pr);
        Node *n = new_node(NK_BYTES, *t);
        n->name = (char *)xmalloc(t->len + 1);
        memcpy(n->name, t->text, t->len);
        n->name[t->len] = '\0';
        n->slen = t->len;
        return n;
    }
    if (t->kind == TK_STR) {
        advance(pr);
        Node *n = new_node(NK_STR, *t);
        n->name = (char *)xmalloc(t->len + 1);
        memcpy(n->name, t->text, t->len);
        n->name[t->len] = '\0';
        n->slen = t->len;
        return n;
    }
    if (tok_is_kw(t, "true") || tok_is_kw(t, "false")) {
        bool v = tok_is_kw(t, "true");
        advance(pr);
        Node *n = new_node(NK_BOOL, *t);
        n->flag = v;
        return n;
    }
    if (tok_is_kw(t, "undefined")) {
        advance(pr);
        return new_node(NK_UNDEFINED, *t);
    }
    if (tok_is_kw(t, "new") && tok_is_kw(peek(pr, 1), "Array")) {
        /* new Array(n).fill(val) -> Vec filled with n copies of val */
        advance(pr); /* new */
        advance(pr); /* Array */
        expect_tok(pr, TK_LPAREN, "'('");
        Node *len_e = parse_expr(pr);
        expect_tok(pr, TK_RPAREN, "')'");
        expect_tok(pr, TK_DOT, "'.'");
        if (!accept_kw(pr, "fill")) { fprintf(stderr, "%s:%d: expected fill\n", pr->lx->file, t->line); exit(1); }
        expect_tok(pr, TK_LPAREN, "'('");
        Node *val_e = parse_expr(pr);
        expect_tok(pr, TK_RPAREN, "')'");
        Node *c = new_node(NK_CALL, *t);
        Node *id = new_node(NK_IDENT, *t); id->name = xstrdup("__vok_array_fill");
        c->a = id;
        nl_push(&c->list, len_e);
        nl_push(&c->list, val_e);
        return c;
    }
    if (t->kind == TK_IDENT) {
        advance(pr);
        Node *n = new_node(NK_IDENT, *t);
        n->name = tok_dup(t);
        return n;
    }
    if (t->kind == TK_LPAREN) {
        advance(pr);
        Node *e = parse_expr(pr);
        expect_tok(pr, TK_RPAREN, "')'");
        return e;
    }
    if (t->kind == TK_LBRACK) {
        advance(pr);
        Node *n = new_node(NK_ARRAY, *t);
        while (peek(pr, 0)->kind != TK_RBRACK && peek(pr, 0)->kind != TK_EOF) {
            if (peek(pr, 0)->kind == TK_DOT3) {
                Tok *st = advance(pr);
                Node *sp = new_node(NK_SPREAD, *st);
                sp->a = parse_expr(pr);
                nl_push(&n->list, sp);
            } else {
                nl_push(&n->list, parse_expr(pr));
            }
            if (!accept_tok(pr, TK_COMMA)) break;
        }
        expect_tok(pr, TK_RBRACK, "']'");
        return n;
    }
    if (t->kind == TK_LBRACE) {
        advance(pr);
        Node *n = new_node(NK_RECORD, *t);
        while (peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) {
            if (peek(pr, 0)->kind == TK_DOT3) {
                Tok *st = advance(pr);
                Node *sp = new_node(NK_REC_SPREAD, *st);
                sp->a = parse_expr(pr);
                nl_push(&n->list, sp);
            } else {
                Tok *fk = peek(pr, 0);
                if (fk->kind != TK_IDENT) {
                    fprintf(stderr, "%s:%d:%d: expected field name in record literal\n", pr->lx->file, fk->line, fk->col);
                    exit(1);
                }
                Node *f = new_node(NK_REC_FIELD, *fk);
                f->name = tok_dup(advance(pr));
                if (accept_tok(pr, TK_COLON)) {
                    f->a = parse_expr(pr);
                } else {
                    Node *id = new_node(NK_IDENT, *fk);
                    id->name = xstrdup(f->name);
                    f->a = id;
                }
                nl_push(&n->list, f);
            }
            if (!accept_tok(pr, TK_COMMA)) break;
        }
        expect_tok(pr, TK_RBRACE, "'}'");
        return n;
    }
    fprintf(stderr, "%s:%d:%d: unexpected token in expr (kind=%d '%.*s')\n",
            pr->lx->file, t->line, t->col, (int)t->kind, (int)t->len, t->text ? t->text : "");
    exit(1);
}

static Node *parse_postfix(Parser *pr) {
    Node *e = parse_primary(pr);
    for (;;) {
        Tok *t = peek(pr, 0);
        if (t->kind == TK_LPAREN) {
            advance(pr);
            Node *c = new_node(NK_CALL, *t);
            c->a = e;
            /* `x.wrappingAdd(y)`, the form `vok fmt` writes, is `wrappingAdd(x, y)`. */
            if (e->kind == NK_FIELD && (strcmp(e->name, "wrappingAdd") == 0 || strcmp(e->name, "wrappingSub") == 0 || strcmp(e->name, "wrappingMul") == 0)) {
                nl_push(&c->list, e->a);
                c->a = new_node(NK_IDENT, *t);
                c->a->name = e->name;
            }
            while (peek(pr, 0)->kind != TK_RPAREN && peek(pr, 0)->kind != TK_EOF) {
                nl_push(&c->list, parse_expr(pr));
                if (!accept_tok(pr, TK_COMMA)) break;
            }
            expect_tok(pr, TK_RPAREN, "')'");
            e = c;
        } else if (t->kind == TK_LBRACK) {
            advance(pr);
            Node *ix = new_node(NK_INDEX, *t);
            ix->a = e;
            ix->b = parse_expr(pr);
            expect_tok(pr, TK_RBRACK, "']'");
            e = ix;
        } else if (t->kind == TK_DOT) {
            advance(pr);
            Tok *fn = peek(pr, 0);
            if (fn->kind != TK_IDENT) {
                fprintf(stderr, "%s:%d:%d: expected field name after '.'\n", pr->lx->file, fn->line, fn->col);
                exit(1);
            }
            Node *fl = new_node(NK_FIELD, *fn);
            fl->a = e;
            fl->name = tok_dup(advance(pr));
            e = fl;
        } else if (t->kind == TK_LT && e->kind == NK_FIELD
                   && e->a->kind == NK_IDENT
                   && (strcmp(e->a->name, "Option") == 0 || strcmp(e->a->name, "Vec") == 0)
                   && peek(pr, 1)->kind == TK_IDENT) {
            /* Option.some<T>(x), Option.none<T>(), Vec.withCapacity<T>(n) */
            int save = pr->pos;
            advance(pr); /* < */
            Node *targ = parse_type(pr);
            if (peek(pr, 0)->kind == TK_GT || peek(pr, 0)->kind == TK_SHR) {
                expect_gt(pr);
                if (peek(pr, 0)->kind == TK_LPAREN) {
                    advance(pr);
                    Node *c = new_node(NK_CALL, *t);
                    c->a = e;
                    c->b = targ;
                    while (peek(pr, 0)->kind != TK_RPAREN && peek(pr, 0)->kind != TK_EOF) {
                        nl_push(&c->list, parse_expr(pr));
                        if (!accept_tok(pr, TK_COMMA)) break;
                    }
                    expect_tok(pr, TK_RPAREN, "')'");
                    e = c;
                    continue;
                }
            }
            pr->pos = save;
            break;
        } else if (t->kind == TK_BANG) {
            /* Non-null/Option unwrap postfix x! */
            advance(pr);
            Node *u = new_node(NK_UNWRAP, *t);
            u->a = e;
            e = u;
        } else {
            break;
        }
    }
    return e;
}

static Node *parse_unary(Parser *pr) {
    Tok *t = peek(pr, 0);
    if (t->kind == TK_BANG || t->kind == TK_MINUS || t->kind == TK_PLUS || t->kind == TK_TILDE) {
        advance(pr);
        Node *n = new_node(NK_UNARY, *t);
        n->name = xstrdup(t->kind == TK_BANG ? "!" : t->kind == TK_MINUS ? "-" : t->kind == TK_TILDE ? "~" : "+");
        n->a = parse_unary(pr);
        return n;
    }
    return parse_postfix(pr);
}

static int bin_prec(TokKind k, const char **op_out) {
    switch (k) {
        case TK_OR:      *op_out = "||";  return 1;
        case TK_AND:     *op_out = "&&";  return 2;
        case TK_PIPE:    *op_out = "|";   return 3;
        case TK_CARET:   *op_out = "^";   return 4;
        case TK_AMP:     *op_out = "&";   return 5;
        case TK_EQ3:     *op_out = "==="; return 6;
        case TK_NEQ3:    *op_out = "!=="; return 6;
        case TK_EQ2:     *op_out = "==="; return 6;
        case TK_NEQ:     *op_out = "!=="; return 6;
        case TK_LT:      *op_out = "<";   return 7;
        case TK_LE:      *op_out = "<=";  return 7;
        case TK_GT:      *op_out = ">";   return 7;
        case TK_GE:      *op_out = ">=";  return 7;
        case TK_SHL:     *op_out = "<<";  return 8;
        case TK_SHR:     *op_out = ">>";  return 8;
        case TK_USHR:    *op_out = ">>>"; return 8;
        case TK_PLUS:    *op_out = "+";   return 9;
        case TK_MINUS:   *op_out = "-";   return 9;
        case TK_STAR:    *op_out = "*";   return 10;
        case TK_SLASH:   *op_out = "/";   return 10;
        case TK_PERCENT: *op_out = "%";   return 10;
        default: return 0;
    }
}

static Node *parse_bin(Parser *pr, int min_p) {
    Node *left = parse_unary(pr);
    for (;;) {
        const char *op = NULL;
        int p = bin_prec(peek(pr, 0)->kind, &op);
        if (p == 0 || p < min_p) break;
        Tok *t = advance(pr);
        Node *right = parse_bin(pr, p + 1);
        Node *b = new_node(NK_BINARY, *t);
        b->name = xstrdup(op);
        b->a = left;
        b->b = right;
        left = b;
    }
    return left;
}

static Node *parse_expr(Parser *pr) {
    Node *e = parse_bin(pr, 1);
    if (peek(pr, 0)->kind == TK_QMARK) {
        Tok *t = advance(pr);
        Node *tr = parse_expr(pr);
        expect_tok(pr, TK_COLON, "':'");
        Node *fa = parse_expr(pr);
        Node *n = new_node(NK_TERNARY, *t);
        n->a = e; n->b = tr; n->c = fa;
        return n;
    }
    return e;
}

static Node *parse_block(Parser *pr) {
    Tok *t = peek(pr, 0);
    expect_tok(pr, TK_LBRACE, "'{'");
    Node *blk = new_node(NK_BLOCK, *t);
    while (peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) {
        if (accept_tok(pr, TK_SEMI)) continue;
        nl_push(&blk->list, parse_stmt(pr));
    }
    expect_tok(pr, TK_RBRACE, "'}'");
    return blk;
}

static const char *assign_op_str(TokKind k) {
    switch (k) {
        case TK_EQ:       return "=";
        case TK_PLUSEQ:   return "+=";
        case TK_MINUSEQ:  return "-=";
        case TK_STAREQ:   return "*=";
        case TK_SLASHEQ:  return "/=";
        case TK_PCTEQ:    return "%=";
        case TK_AMPEQ:    return "&=";
        case TK_PIPEEQ:   return "|=";
        case TK_CARETEQ:  return "^=";
        case TK_SHLEQ:    return "<<=";
        case TK_SHREQ:    return ">>=";
        case TK_USHREQ:   return ">>>=";
        default: return NULL;
    }
}

static Node *parse_var_decl(Parser *pr, bool is_export) {
    Tok *t = peek(pr, 0);
    bool is_let = accept_kw(pr, "let");
    if (!is_let && !accept_kw(pr, "const")) die("expected const or let");
    Tok *nm = peek(pr, 0);
    if (nm->kind != TK_IDENT) {
        fprintf(stderr, "%s:%d:%d: expected variable name\n", pr->lx->file, nm->line, nm->col);
        exit(1);
    }
    Node *v = new_node(NK_VAR, *t);
    v->name = tok_dup(advance(pr));
    v->flag = is_let;
    v->uval = is_export ? 1u : 0u;
    if (accept_tok(pr, TK_COLON)) v->a = parse_type(pr);
    if (accept_tok(pr, TK_EQ)) {
        /* Local arrow helper: const name = (p: T, ...): R => expr; */
        if (peek(pr, 0)->kind == TK_LPAREN) {
            int save = pr->pos;
            advance(pr);
            bool looks_arrow = (peek(pr, 0)->kind == TK_RPAREN)
                || (peek(pr, 0)->kind == TK_IDENT && peek(pr, 1)->kind == TK_COLON);
            if (looks_arrow) {
                Node *la = new_node(NK_LOCAL_ARROW, *peek(pr, 0));
                la->name = xstrdup(v->name);
                while (peek(pr, 0)->kind != TK_RPAREN && peek(pr, 0)->kind != TK_EOF) {
                    Tok *pk = peek(pr, 0);
                    Node *pm = new_node(NK_PARAM, *pk);
                    pm->name = tok_dup(advance(pr));
                    expect_tok(pr, TK_COLON, "':'");
                    pm->a = parse_type(pr);
                    nl_push(&la->list, pm);
                    if (!accept_tok(pr, TK_COMMA)) break;
                }
                expect_tok(pr, TK_RPAREN, "')'");
                if (accept_tok(pr, TK_COLON)) la->a = parse_type(pr);
                if (accept_tok(pr, TK_ARROW)) {
                    la->b = parse_expr(pr);
                    accept_tok(pr, TK_SEMI);
                    return la;
                }
            }
            pr->pos = save;
        }
        v->b = parse_expr(pr);
    }
    accept_tok(pr, TK_SEMI);
    return v;
}

static Node *parse_stmt(Parser *pr) {
    Tok *t = peek(pr, 0);
    if (t->kind == TK_LBRACE) return parse_block(pr);
    if (tok_is_kw(t, "const") || tok_is_kw(t, "let")) return parse_var_decl(pr, false);
    if (accept_kw(pr, "if")) {
        Node *n = new_node(NK_IF, *t);
        expect_tok(pr, TK_LPAREN, "'('");
        n->a = parse_expr(pr);
        expect_tok(pr, TK_RPAREN, "')'");
        n->b = parse_stmt(pr);
        if (accept_kw(pr, "else")) n->c = parse_stmt(pr);
        return n;
    }
    if (accept_kw(pr, "while")) {
        Node *n = new_node(NK_WHILE, *t);
        expect_tok(pr, TK_LPAREN, "'('");
        n->a = parse_expr(pr);
        expect_tok(pr, TK_RPAREN, "')'");
        n->b = parse_stmt(pr);
        return n;
    }
    if (accept_kw(pr, "for")) {
        expect_tok(pr, TK_LPAREN, "'('");
        if ((tok_is_kw(peek(pr, 0), "const") || tok_is_kw(peek(pr, 0), "let"))
            && peek(pr, 1)->kind == TK_LBRACK) {
            /* Tuple destructuring: for (const [a, b] of [[x1, y1], ...]) */
            advance(pr); /* const/let */
            advance(pr); /* [ */
            char *v1 = tok_dup(advance(pr));
            expect_tok(pr, TK_COMMA, "','");
            char *v2 = tok_dup(advance(pr));
            expect_tok(pr, TK_RBRACK, "']'");
            if (!accept_kw(pr, "of")) { fprintf(stderr, "%s:%d: expected of\n", pr->lx->file, t->line); exit(1); }
            Node *it = parse_expr(pr);
            expect_tok(pr, TK_RPAREN, "')'");
            Node *body = parse_stmt(pr);
            if (it->kind == NK_ARRAY) {
                Node *outer = new_node(NK_BLOCK, *t);
                for (int k = 0; k < it->list.count; k++) {
                    Node *pair = it->list.items[k];
                    Node *blk = new_node(NK_BLOCK, *t);
                    Node *d1 = new_node(NK_VAR, *t); d1->name = xstrdup(v1); d1->b = pair->list.items[0];
                    Node *d2 = new_node(NK_VAR, *t); d2->name = xstrdup(v2); d2->b = pair->list.items[1];
                    nl_push(&blk->list, d1);
                    nl_push(&blk->list, d2);
                    nl_push(&blk->list, body);
                    nl_push(&outer->list, blk);
                }
                free(v1); free(v2);
                return outer;
            }
            fprintf(stderr, "%s:%d: unsupported destructuring for-of\n", pr->lx->file, t->line);
            exit(1);
        }
        if ((tok_is_kw(peek(pr, 0), "const") || tok_is_kw(peek(pr, 0), "let"))
            && peek(pr, 1)->kind == TK_IDENT && tok_is_kw(peek(pr, 2), "of")) {
            advance(pr); /* const/let */
            char *var = tok_dup(advance(pr));
            advance(pr); /* of */
            Node *it = parse_expr(pr);
            expect_tok(pr, TK_RPAREN, "')'");
            Node *body = parse_stmt(pr);
            if (it->kind == NK_CALL && it->a->kind == NK_IDENT && strcmp(it->a->name, "range") == 0 && it->list.count == 2) {
                Node *n = new_node(NK_FOR_RANGE, *t);
                n->name = var;
                n->a = it->list.items[0];
                n->b = it->list.items[1];
                n->c = body;
                return n;
            }
            Node *n = new_node(NK_FOR_OF, *t);
            n->name = var;
            n->a = it;
            n->b = body;
            return n;
        }
        Node *n = new_node(NK_FOR, *t);
        if (peek(pr, 0)->kind != TK_SEMI) {
            if (tok_is_kw(peek(pr, 0), "let") || tok_is_kw(peek(pr, 0), "const")) {
                n->a = parse_var_decl(pr, false);
            } else {
                n->a = parse_expr(pr);
                if (assign_op_str(peek(pr, 0)->kind)) {
                    Tok *ot = advance(pr);
                    Node *as = new_node(NK_ASSIGN, *ot);
                    as->name = xstrdup(assign_op_str(ot->kind));
                    as->a = n->a;
                    as->b = parse_expr(pr);
                    n->a = as;
                }
                expect_tok(pr, TK_SEMI, "';'");
            }
        } else {
            advance(pr);
        }
        if (peek(pr, 0)->kind != TK_SEMI) n->b = parse_expr(pr);
        expect_tok(pr, TK_SEMI, "';'");
        if (peek(pr, 0)->kind != TK_RPAREN) {
            Node *st = parse_expr(pr);
            if (assign_op_str(peek(pr, 0)->kind)) {
                Tok *ot = advance(pr);
                Node *as = new_node(NK_ASSIGN, *ot);
                as->name = xstrdup(assign_op_str(ot->kind));
                as->a = st;
                as->b = parse_expr(pr);
                st = as;
            }
            n->c = st;
        }
        expect_tok(pr, TK_RPAREN, "')'");
        n->d = parse_stmt(pr);
        return n;
    }
    if (accept_kw(pr, "switch")) {
        Node *n = new_node(NK_SWITCH, *t);
        expect_tok(pr, TK_LPAREN, "'('");
        n->a = parse_expr(pr);
        expect_tok(pr, TK_RPAREN, "')'");
        expect_tok(pr, TK_LBRACE, "'{'");
        while (peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) {
            Node *cs = new_node(NK_CASE, *peek(pr, 0));
            if (accept_kw(pr, "case")) {
                cs->a = parse_expr(pr);
                expect_tok(pr, TK_COLON, "':'");
            } else if (accept_kw(pr, "default")) {
                cs->flag = true;
                expect_tok(pr, TK_COLON, "':'");
            } else {
                fprintf(stderr, "%s:%d:%d: expected case or default\n", pr->lx->file, peek(pr, 0)->line, peek(pr, 0)->col);
                exit(1);
            }
            while (!tok_is_kw(peek(pr, 0), "case") && !tok_is_kw(peek(pr, 0), "default")
                   && peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) {
                if (accept_tok(pr, TK_SEMI)) continue;
                nl_push(&cs->list, parse_stmt(pr));
            }
            nl_push(&n->list, cs);
        }
        expect_tok(pr, TK_RBRACE, "'}'");
        return n;
    }
    if (accept_kw(pr, "return")) {
        Node *n = new_node(NK_RETURN, *t);
        if (peek(pr, 0)->kind != TK_SEMI && peek(pr, 0)->kind != TK_RBRACE) n->a = parse_expr(pr);
        accept_tok(pr, TK_SEMI);
        return n;
    }
    if (accept_kw(pr, "break")) {
        accept_tok(pr, TK_SEMI);
        return new_node(NK_BREAK, *t);
    }
    if (accept_kw(pr, "continue")) {
        accept_tok(pr, TK_SEMI);
        return new_node(NK_CONTINUE, *t);
    }
    Node *e = parse_expr(pr);
    const char *aop = assign_op_str(peek(pr, 0)->kind);
    if (aop) {
        Tok *ot = advance(pr);
        Node *as = new_node(NK_ASSIGN, *ot);
        as->name = xstrdup(aop);
        as->a = e;
        as->b = parse_expr(pr);
        accept_tok(pr, TK_SEMI);
        return as;
    }
    Node *es = new_node(NK_EXPR_STMT, *t);
    es->a = e;
    accept_tok(pr, TK_SEMI);
    return es;
}

static Node *parse_top_decl(Parser *pr) {
    Tok *t = peek(pr, 0);
    bool is_export = accept_kw(pr, "export");
    t = peek(pr, 0);
    if (accept_kw(pr, "import")) {
        Node *imp = new_node(NK_IMPORT, *t);
        expect_tok(pr, TK_LBRACE, "'{'");
        while (peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) {
            Tok *orig = peek(pr, 0);
            Node *it = new_node(NK_IDENT, *orig);
            it->name = tok_dup(advance(pr));
            if (accept_kw(pr, "as")) {
                it->a = new_node(NK_IDENT, *peek(pr, 0));
                it->a->name = tok_dup(advance(pr));
            }
            nl_push(&imp->list, it);
            if (!accept_tok(pr, TK_COMMA)) break;
        }
        expect_tok(pr, TK_RBRACE, "'}'");
        if (!accept_kw(pr, "from")) { fprintf(stderr, "%s:%d: expected from\n", pr->lx->file, t->line); exit(1); }
        Tok *mod = peek(pr, 0);
        if (mod->kind != TK_STR) { fprintf(stderr, "%s:%d: expected module string\n", pr->lx->file, mod->line); exit(1); }
        imp->name = xstrndup(mod->text, mod->len);
        advance(pr);
        accept_tok(pr, TK_SEMI);
        return imp;
    }
    if (is_export && peek(pr, 0)->kind == TK_LBRACE) {
        Node *re = new_node(NK_REEXPORT, *t);
        advance(pr);
        while (peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) {
            Tok *orig = peek(pr, 0);
            Node *it = new_node(NK_IDENT, *orig);
            it->name = tok_dup(advance(pr));
            if (accept_kw(pr, "as")) {
                it->a = new_node(NK_IDENT, *peek(pr, 0));
                it->a->name = tok_dup(advance(pr));
            }
            nl_push(&re->list, it);
            if (!accept_tok(pr, TK_COMMA)) break;
        }
        expect_tok(pr, TK_RBRACE, "'}'");
        if (!accept_kw(pr, "from")) { fprintf(stderr, "%s:%d: expected from\n", pr->lx->file, t->line); exit(1); }
        Tok *mod = peek(pr, 0);
        re->name = xstrndup(mod->text, mod->len);
        advance(pr);
        accept_tok(pr, TK_SEMI);
        return re;
    }
    if (accept_kw(pr, "declare")) {
        /* Skip `declare function ...;` — native hooks are provided by rt.h / host.c */
        Node *d = new_node(NK_DECLARE, *t);
        accept_kw(pr, "function");
        d->name = tok_dup(advance(pr));
        while (peek(pr, 0)->kind != TK_SEMI && peek(pr, 0)->kind != TK_EOF) advance(pr);
        accept_tok(pr, TK_SEMI);
        return d;
    }
    if (accept_kw(pr, "type")) {
        Node *td = new_node(NK_TYPEDEF, *t);
        td->flag = is_export;
        td->name = tok_dup(advance(pr));
        expect_tok(pr, TK_EQ, "'='");
        expect_tok(pr, TK_LBRACE, "'{'");
        while (peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) {
            if (accept_tok(pr, TK_SEMI)) continue;
            Tok *fk = peek(pr, 0);
            Node *f = new_node(NK_PARAM, *fk);
            f->name = tok_dup(advance(pr));
            expect_tok(pr, TK_COLON, "':'");
            f->a = parse_type(pr);
            nl_push(&td->list, f);
            if (!accept_tok(pr, TK_SEMI)) accept_tok(pr, TK_COMMA);
        }
        expect_tok(pr, TK_RBRACE, "'}'");
        accept_tok(pr, TK_SEMI);
        return td;
    }
    if (tok_is_kw(t, "const") || tok_is_kw(t, "let")) {
        return parse_var_decl(pr, is_export);
    }
    if (accept_kw(pr, "function")) {
        Node *fn = new_node(NK_FN, *t);
        fn->flag = is_export;
        fn->name = tok_dup(advance(pr));
        expect_tok(pr, TK_LPAREN, "'('");
        while (peek(pr, 0)->kind != TK_RPAREN && peek(pr, 0)->kind != TK_EOF) {
            Tok *pk = peek(pr, 0);
            Node *pm = new_node(NK_PARAM, *pk);
            pm->name = tok_dup(advance(pr));
            expect_tok(pr, TK_COLON, "':'");
            pm->a = parse_type(pr);
            pm->flag = pm->a->flag; /* mut param */
            if (accept_tok(pr, TK_EQ)) pm->b = parse_expr(pr); /* default arg */
            nl_push(&fn->list, pm);
            if (!accept_tok(pr, TK_COMMA)) break;
        }
        expect_tok(pr, TK_RPAREN, "')'");
        if (accept_tok(pr, TK_COLON)) fn->a = parse_type(pr);
        /* Skip optional `effects { ... }` clause if present */
        if (accept_kw(pr, "effects")) {
            expect_tok(pr, TK_LBRACE, "'{'");
            while (peek(pr, 0)->kind != TK_RBRACE && peek(pr, 0)->kind != TK_EOF) advance(pr);
            expect_tok(pr, TK_RBRACE, "'}'");
        }
        fn->b = parse_block(pr);
        return fn;
    }
    fprintf(stderr, "%s:%d:%d: unexpected top-level token (kind=%d '%.*s')\n",
            pr->lx->file, t->line, t->col, (int)t->kind, (int)t->len, t->text ? t->text : "");
    exit(1);
}

/* --- Module & Symbol tables --- */
typedef struct {
    char *local_name;
    int owner_mod;
    char *orig_name;
} ImportBind;

typedef struct {
    char *name;
    int tid;
    bool is_mut;
    bool is_param;
    char *c_name;
} VarBind;

typedef struct {
    char *name;
    int ret_tid;
    int param_count;
    int *param_tids;
    bool *param_mut;
    Node **param_defaults;
    Node *node;
    int mod_idx;
} FnSig;

typedef struct {
    char *name;
    int tid;
    bool is_let;
    Node *node;
    int mod_idx;
} GlobalSig;

typedef struct {
    char *name;
    int mod_idx;
    int struct_id;
    int field_count;
    char **field_names;
    int *field_tids;
    Node *node;
    bool emitted;
} StructDef;

typedef struct {
    int idx;
    char *mod_name;
    char *path;
    Lexed lx;
    NodeList decls;
    ImportBind *imports;
    int imp_count, imp_cap;
    ImportBind *reexports;
    int reexp_count, reexp_cap;
    FnSig *fns;
    int fn_count, fn_cap;
    GlobalSig *globals;
    int g_count, g_cap;
} Module;

static Module *g_mods = NULL;
static int g_mod_count = 0;

static StructDef *g_structs = NULL;
static int g_struct_count = 0, g_struct_cap = 0;

static int find_mod(const char *name) {
    for (int i = 0; i < g_mod_count; i++) {
        if (strcmp(g_mods[i].mod_name, name) == 0) return i;
    }
    const char *rel = name;
    if (rel[0] == '.' && rel[1] == '/') rel += 2;
    for (int i = 0; i < g_mod_count; i++) {
        const char *p = g_mods[i].path;
        size_t pl = strlen(p), rl = strlen(rel);
        if (pl >= rl && strcmp(p + pl - rl, rel) == 0 && (pl == rl || p[pl - rl - 1] == '/')) {
            return i;
        }
    }
    return -1;
}

static void add_import(Module *m, const char *local, int owner, const char *orig) {
    if (m->imp_count == m->imp_cap) {
        m->imp_cap = m->imp_cap ? m->imp_cap * 2 : 32;
        m->imports = (ImportBind *)xrealloc(m->imports, (size_t)m->imp_cap * sizeof(ImportBind));
    }
    m->imports[m->imp_count].local_name = xstrdup(local);
    m->imports[m->imp_count].owner_mod = owner;
    m->imports[m->imp_count].orig_name = xstrdup(orig);
    m->imp_count++;
}

static void add_reexport(Module *m, const char *exported, int owner, const char *orig) {
    if (m->reexp_count == m->reexp_cap) {
        m->reexp_cap = m->reexp_cap ? m->reexp_cap * 2 : 8;
        m->reexports = (ImportBind *)xrealloc(m->reexports, (size_t)m->reexp_cap * sizeof(ImportBind));
    }
    m->reexports[m->reexp_count].local_name = xstrdup(exported);
    m->reexports[m->reexp_count].owner_mod = owner;
    m->reexports[m->reexp_count].orig_name = xstrdup(orig);
    m->reexp_count++;
}

static void resolve_reexport(int mod_idx, const char *name, int *out_mod, const char **out_orig, int depth) {
    if (depth > 8) { *out_mod = mod_idx; *out_orig = name; return; }
    Module *m = &g_mods[mod_idx];
    for (int i = 0; i < m->reexp_count; i++) {
        if (strcmp(m->reexports[i].local_name, name) == 0) {
            resolve_reexport(m->reexports[i].owner_mod, m->reexports[i].orig_name, out_mod, out_orig, depth + 1);
            return;
        }
    }
    *out_mod = mod_idx;
    *out_orig = name;
}

static int find_struct_in_mod(int mod_idx, const char *name) {
    for (int i = 0; i < g_struct_count; i++) {
        if (g_structs[i].mod_idx == mod_idx && strcmp(g_structs[i].name, name) == 0) return i;
    }
    /* Check imports */
    Module *m = &g_mods[mod_idx];
    for (int i = 0; i < m->imp_count; i++) {
        if (strcmp(m->imports[i].local_name, name) == 0) {
            for (int j = 0; j < g_struct_count; j++) {
                if (g_structs[j].mod_idx == m->imports[i].owner_mod && strcmp(g_structs[j].name, m->imports[i].orig_name) == 0)
                    return j;
            }
        }
    }
    return -1;
}

static int resolve_type(int mod_idx, Node *tn) {
    if (!tn) return T_VOID;
    const char *n = tn->name;
    if (strcmp(n, "void") == 0) return T_VOID;
    if (strcmp(n, "bool") == 0 || strcmp(n, "boolean") == 0) return T_BOOL;
    if (strcmp(n, "i64") == 0) return T_I64;
    if (strcmp(n, "u64") == 0) return T_U64;
    if (strcmp(n, "i32") == 0) return T_I32;
    if (strcmp(n, "u8") == 0) return T_U8;
    if (strcmp(n, "f64") == 0 || strcmp(n, "number") == 0) return T_F64;
    if (strcmp(n, "bytes") == 0 || strcmp(n, "string") == 0) return T_BYTES;
    if (strcmp(n, "View") == 0) {
        int sub = resolve_type(mod_idx, tn->a);
        return sub == T_U64 ? T_VIEW_U64 : T_VIEW_I64;
    }
    if (strcmp(n, "MutableView") == 0) {
        int sub = resolve_type(mod_idx, tn->a);
        return sub == T_U64 ? T_MVIEW_U64 : T_MVIEW_I64;
    }
    if (strcmp(n, "Vec") == 0) {
        int sub = resolve_type(mod_idx, tn->a);
        return get_type(TY_VEC, sub);
    }
    if (strcmp(n, "Option") == 0) {
        int sub = resolve_type(mod_idx, tn->a);
        return get_type(TY_OPTION, sub);
    }
    if (strcmp(n, "__anon_struct") == 0) {
        if (g_struct_count == g_struct_cap) {
            g_struct_cap = g_struct_cap ? g_struct_cap * 2 : 64;
            g_structs = (StructDef *)xrealloc(g_structs, (size_t)g_struct_cap * sizeof(StructDef));
        }
        int sid = g_struct_count++;
        StructDef *sd = &g_structs[sid];
        memset(sd, 0, sizeof(*sd));
        char sbuf[64]; snprintf(sbuf, sizeof(sbuf), "__anon_%d", sid);
        sd->name = xstrdup(sbuf);
        sd->mod_idx = mod_idx;
        sd->struct_id = sid;
        sd->node = tn;
        sd->field_count = tn->list.count;
        sd->field_names = (char **)xmalloc((size_t)sd->field_count * sizeof(char *));
        sd->field_tids = (int *)xmalloc((size_t)sd->field_count * sizeof(int));
        for (int j = 0; j < sd->field_count; j++) {
            sd->field_names[j] = tn->list.items[j]->name;
            sd->field_tids[j] = resolve_type(mod_idx, tn->list.items[j]->a);
        }
        return get_type(TY_STRUCT, sid);
    }
    int sid = find_struct_in_mod(mod_idx, n);
    if (sid >= 0) return get_type(TY_STRUCT, sid);
    fprintf(stderr, "%s:%d:%d: unknown type '%s'\n", g_mods[mod_idx].path, tn->line, tn->col, n);
    exit(1);
}

static FnSig *find_fn(int mod_idx, const char *name) {
    Module *m = &g_mods[mod_idx];
    for (int i = 0; i < m->fn_count; i++) {
        if (strcmp(m->fns[i].name, name) == 0) return &m->fns[i];
    }
    for (int i = 0; i < m->imp_count; i++) {
        if (strcmp(m->imports[i].local_name, name) == 0) {
            Module *om = &g_mods[m->imports[i].owner_mod];
            for (int j = 0; j < om->fn_count; j++) {
                if (strcmp(om->fns[j].name, m->imports[i].orig_name) == 0) return &om->fns[j];
            }
        }
    }
    return NULL;
}

static GlobalSig *find_global(int mod_idx, const char *name) {
    Module *m = &g_mods[mod_idx];
    for (int i = 0; i < m->g_count; i++) {
        if (strcmp(m->globals[i].name, name) == 0) return &m->globals[i];
    }
    for (int i = 0; i < m->imp_count; i++) {
        if (strcmp(m->imports[i].local_name, name) == 0) {
            Module *om = &g_mods[m->imports[i].owner_mod];
            for (int j = 0; j < om->g_count; j++) {
                if (strcmp(om->globals[j].name, m->imports[i].orig_name) == 0) return &om->globals[j];
            }
        }
    }
    return NULL;
}

/* --- Scope & Codegen --- */
typedef struct {
    VarBind *vars;
    int count, cap;
    int mod_idx;
    int ret_tid;
    int tmp_id;
    int cur_depth;
    int loop_depth;
    int switch_end_label; /* >0 when inside a switch outside inner loops */
} FnCtx;

static void ctx_push_var(FnCtx *ctx, const char *name, int tid, bool is_mut, bool is_param, const char *c_name) {
    if (ctx->count == ctx->cap) {
        ctx->cap = ctx->cap ? ctx->cap * 2 : 32;
        ctx->vars = (VarBind *)xrealloc(ctx->vars, (size_t)ctx->cap * sizeof(VarBind));
    }
    ctx->vars[ctx->count].name = xstrdup(name);
    ctx->vars[ctx->count].tid = tid;
    ctx->vars[ctx->count].is_mut = is_mut;
    ctx->vars[ctx->count].is_param = is_param;
    ctx->vars[ctx->count].c_name = xstrdup(c_name);
    ctx->count++;
}

static VarBind *ctx_find_var(FnCtx *ctx, const char *name) {
    for (int i = ctx->count - 1; i >= 0; i--) {
        if (strcmp(ctx->vars[i].name, name) == 0) return &ctx->vars[i];
    }
    return NULL;
}

typedef struct {
    char *name;
    char *c_name;
    int ret_tid;
    int param_count;
    int *param_tids;
} LocalArrow;

static LocalArrow *g_larrows = NULL;
static int g_larrow_count = 0, g_larrow_cap = 0;
static SB g_hoisted_fns = {0};

static LocalArrow *find_local_arrow(const char *name) {
    for (int i = g_larrow_count - 1; i >= 0; i--) {
        if (strcmp(g_larrows[i].name, name) == 0) return &g_larrows[i];
    }
    return NULL;
}

static int find_struct_by_fields(Node *rec) {
    for (int i = 0; i < g_struct_count; i++) {
        StructDef *sd = &g_structs[i];
        if (sd->field_count != rec->list.count) continue;
        bool ok = true;
        for (int j = 0; j < rec->list.count; j++) {
            const char *fn = rec->list.items[j]->name;
            bool found = false;
            for (int k = 0; k < sd->field_count; k++) {
                if (strcmp(sd->field_names[k], fn) == 0) { found = true; break; }
            }
            if (!found) { ok = false; break; }
        }
        if (ok) return i;
    }
    return -1;
}

static int struct_field_type(int sid, const char *fname) {
    StructDef *sd = &g_structs[sid];
    for (int i = 0; i < sd->field_count; i++) {
        if (strcmp(sd->field_names[i], fname) == 0) return sd->field_tids[i];
    }
    fprintf(stderr, "stage0: struct %s has no field '%s'\n", sd->name, fname);
    exit(1);
}

static int infer_expr(FnCtx *ctx, Node *e, int hint_tid) {
    if (!e) return T_VOID;
    switch (e->kind) {
        case NK_INT: return e->tid = T_I64;
        case NK_UINT: return e->tid = T_U64;
        case NK_FLOAT: return e->tid = T_F64;
        case NK_BOOL: return e->tid = T_BOOL;
        case NK_BYTES:
        case NK_STR: return e->tid = T_BYTES;
        case NK_UNDEFINED:
            return e->tid = (hint_tid >= 0 && g_types[hint_tid].kind == TY_OPTION) ? hint_tid : T_UNKNOWN;
        case NK_UNWRAP: {
            int ot = infer_expr(ctx, e->a, T_UNKNOWN);
            if (ot >= 0 && g_types[ot].kind == TY_OPTION) return e->tid = g_types[ot].sub;
            return e->tid = ot;
        }
        case NK_IDENT: {
            VarBind *vb = ctx_find_var(ctx, e->name);
            if (vb) return e->tid = vb->tid;
            GlobalSig *gs = find_global(ctx->mod_idx, e->name);
            if (gs) return e->tid = gs->tid;
            return e->tid = T_I64;
        }
        case NK_UNARY: {
            int st = infer_expr(ctx, e->a, hint_tid);
            if (strcmp(e->name, "!") == 0) return e->tid = T_BOOL;
            return e->tid = st;
        }
        case NK_BINARY: {
            const char *op = e->name;
            if (strcmp(op, "===") == 0 || strcmp(op, "!==") == 0 || strcmp(op, "<") == 0
                || strcmp(op, "<=") == 0 || strcmp(op, ">") == 0 || strcmp(op, ">=") == 0
                || strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
                infer_expr(ctx, e->a, T_UNKNOWN);
                infer_expr(ctx, e->b, T_UNKNOWN);
                return e->tid = T_BOOL;
            }
            int lt = infer_expr(ctx, e->a, hint_tid);
            int rt = infer_expr(ctx, e->b, lt);
            if (strcmp(op, "+") == 0 && (lt == T_BYTES || rt == T_BYTES)) return e->tid = T_BYTES;
            if (strcmp(op, "<<") == 0 || strcmp(op, ">>") == 0 || strcmp(op, ">>>") == 0) return e->tid = lt;
            if (lt == T_F64 || rt == T_F64) return e->tid = T_F64;
            if (lt == T_U64 || rt == T_U64) return e->tid = T_U64;
            return e->tid = (lt != T_UNKNOWN ? lt : rt);
        }
        case NK_TERNARY: {
            infer_expr(ctx, e->a, T_BOOL);
            int bt = infer_expr(ctx, e->b, hint_tid);
            int ct = infer_expr(ctx, e->c, hint_tid != T_UNKNOWN ? hint_tid : bt);
            if (e->b->kind == NK_UNDEFINED && ct != T_UNKNOWN) {
                return e->tid = (g_types[ct].kind == TY_OPTION) ? ct : get_type(TY_OPTION, ct);
            }
            if (e->c->kind == NK_UNDEFINED && bt != T_UNKNOWN) {
                return e->tid = (g_types[bt].kind == TY_OPTION) ? bt : get_type(TY_OPTION, bt);
            }
            if (bt != T_UNKNOWN) return e->tid = bt;
            return e->tid = ct;
        }
        case NK_FIELD: {
            int ot = infer_expr(ctx, e->a, T_UNKNOWN);
            if (ot >= 0 && g_types[ot].kind == TY_STRUCT) return e->tid = struct_field_type(g_types[ot].sub, e->name);
            if (ot >= 0 && g_types[ot].kind == TY_OPTION) {
                int sub = g_types[ot].sub;
                if (sub >= 0 && g_types[sub].kind == TY_STRUCT) return e->tid = struct_field_type(g_types[sub].sub, e->name);
            }
            if (strcmp(e->name, "length") == 0) return e->tid = T_I64;
            return e->tid = T_I64;
        }
        case NK_INDEX: {
            int ot = infer_expr(ctx, e->a, T_UNKNOWN);
            infer_expr(ctx, e->b, T_I64);
            if (ot == T_BYTES) return e->tid = T_U64;
            if (ot == T_VIEW_I64 || ot == T_MVIEW_I64) return e->tid = T_I64;
            if (ot == T_VIEW_U64 || ot == T_MVIEW_U64) return e->tid = T_U64;
            if (ot >= 0 && g_types[ot].kind == TY_VEC) return e->tid = g_types[ot].sub;
            return e->tid = T_I64;
        }
        case NK_ARRAY: {
            if (hint_tid >= 0 && g_types[hint_tid].kind == TY_VEC) {
                int elem = g_types[hint_tid].sub;
                for (int i = 0; i < e->list.count; i++) {
                    Node *it = e->list.items[i];
                    if (it->kind == NK_SPREAD) infer_expr(ctx, it->a, hint_tid);
                    else infer_expr(ctx, it, elem);
                }
                return e->tid = hint_tid;
            }
            int elem = T_I64;
            if (e->list.count > 0) {
                Node *it = e->list.items[0];
                if (it->kind == NK_SPREAD) {
                    int vt = infer_expr(ctx, it->a, T_UNKNOWN);
                    elem = (vt >= 0 && g_types[vt].kind == TY_VEC) ? g_types[vt].sub : T_I64;
                } else elem = infer_expr(ctx, it, T_UNKNOWN);
            }
            for (int i = 1; i < e->list.count; i++) {
                Node *it = e->list.items[i];
                if (it->kind == NK_SPREAD) infer_expr(ctx, it->a, get_type(TY_VEC, elem));
                else infer_expr(ctx, it, elem);
            }
            return e->tid = get_type(TY_VEC, elem);
        }
        case NK_RECORD: {
            int sid = -1;
            if (hint_tid >= 0 && g_types[hint_tid].kind == TY_STRUCT) sid = g_types[hint_tid].sub;
            else {
                for (int i = 0; i < e->list.count; i++) {
                    if (e->list.items[i]->kind == NK_REC_SPREAD) {
                        int bt = infer_expr(ctx, e->list.items[i]->a, T_UNKNOWN);
                        if (bt >= 0 && g_types[bt].kind == TY_STRUCT) { sid = g_types[bt].sub; break; }
                    }
                }
                if (sid < 0) sid = find_struct_by_fields(e);
            }
            if (sid < 0) {
                fprintf(stderr, "%s:%d:%d: cannot resolve record literal type\n", g_mods[ctx->mod_idx].path, e->line, e->col);
                exit(1);
            }
            for (int i = 0; i < e->list.count; i++) {
                Node *f = e->list.items[i];
                if (f->kind == NK_REC_SPREAD) infer_expr(ctx, f->a, get_type(TY_STRUCT, sid));
                else {
                    int ft = struct_field_type(sid, f->name);
                    infer_expr(ctx, f->a, ft);
                }
            }
            return e->tid = get_type(TY_STRUCT, sid);
        }
        case NK_CALL: {
            if (e->a->kind == NK_FIELD) {
                if (e->a->a->kind == NK_IDENT && strcmp(e->a->a->name, "Vec") == 0
                    && strcmp(e->a->name, "withCapacity") == 0) {
                    int sub = e->b ? resolve_type(ctx->mod_idx, e->b) : T_U8;
                    if (e->list.count > 0) infer_expr(ctx, e->list.items[0], T_I64);
                    if (sub == T_U8 || hint_tid == T_BYTES) return e->tid = T_BYTES;
                    return e->tid = get_type(TY_VEC, sub);
                }
                if (e->a->a->kind == NK_IDENT && strcmp(e->a->a->name, "Option") == 0) {
                    int sub = e->b ? resolve_type(ctx->mod_idx, e->b) : (hint_tid >= 0 && g_types[hint_tid].kind == TY_OPTION ? g_types[hint_tid].sub : T_I64);
                    if (strcmp(e->a->name, "some") == 0 && e->list.count > 0) {
                        infer_expr(ctx, e->list.items[0], sub);
                    }
                    return e->tid = get_type(TY_OPTION, sub);
                }
                int ot = infer_expr(ctx, e->a->a, T_UNKNOWN);
                if (strcmp(e->a->name, "push") == 0) {
                    int elem = (ot == T_BYTES) ? T_U64 : (g_types[ot].kind == TY_VEC ? g_types[ot].sub : T_I64);
                    for (int i = 0; i < e->list.count; i++) infer_expr(ctx, e->list.items[i], elem);
                    return e->tid = T_VOID;
                }
                if (strcmp(e->a->name, "slice") == 0) {
                    for (int i = 0; i < e->list.count; i++) infer_expr(ctx, e->list.items[i], T_I64);
                    return e->tid = ot;
                }
                if (strcmp(e->a->name, "startsWith") == 0 || strcmp(e->a->name, "endsWith") == 0 || strcmp(e->a->name, "includes") == 0) {
                    for (int i = 0; i < e->list.count; i++) infer_expr(ctx, e->list.items[i], T_BYTES);
                    return e->tid = T_BOOL;
                }
                if (strcmp(e->a->name, "indexOf") == 0) {
                    if (e->list.count > 0) infer_expr(ctx, e->list.items[0], T_BYTES);
                    if (e->list.count > 1) infer_expr(ctx, e->list.items[1], T_I64);
                    return e->tid = T_I64;
                }
                fprintf(stderr, "%s:%d:%d: unknown method '.%s'\n", g_mods[ctx->mod_idx].path, e->line, e->col, e->a->name);
                return e->tid = T_I64;
            }
            if (e->a->kind == NK_IDENT) {
                const char *fn = e->a->name;
                if (strcmp(fn, "i64") == 0) { infer_expr(ctx, e->list.items[0], T_UNKNOWN); return e->tid = T_I64; }
                if (strcmp(fn, "u64") == 0) { infer_expr(ctx, e->list.items[0], T_UNKNOWN); return e->tid = T_U64; }
                if (strcmp(fn, "u8") == 0)  { infer_expr(ctx, e->list.items[0], T_UNKNOWN); return e->tid = T_U8; }
                if (strcmp(fn, "i32") == 0) { infer_expr(ctx, e->list.items[0], T_UNKNOWN); return e->tid = T_I32; }
                if (strcmp(fn, "f64") == 0) { infer_expr(ctx, e->list.items[0], T_UNKNOWN); return e->tid = T_F64; }
                if (strcmp(fn, "string") == 0 || strcmp(fn, "utf8") == 0) {
                    infer_expr(ctx, e->list.items[0], T_UNKNOWN);
                    return e->tid = T_BYTES;
                }
                if (strcmp(fn, "assert") == 0) {
                    infer_expr(ctx, e->list.items[0], T_BOOL);
                    return e->tid = T_VOID;
                }
                if (strcmp(fn, "trailingZeros") == 0 || strcmp(fn, "leadingZeros") == 0 || strcmp(fn, "popcount") == 0 || strcmp(fn, "countOnes") == 0) {
                    infer_expr(ctx, e->list.items[0], T_U64);
                    return e->tid = T_I64;
                }
                if (strcmp(fn, "min") == 0 || strcmp(fn, "max") == 0) {
                    int t0 = infer_expr(ctx, e->list.items[0], hint_tid);
                    infer_expr(ctx, e->list.items[1], t0);
                    return e->tid = t0;
                }
                if (strcmp(fn, "abs") == 0) {
                    return e->tid = infer_expr(ctx, e->list.items[0], hint_tid);
                }
                if (strcmp(fn, "_read_u64") == 0) {
                    infer_expr(ctx, e->list.items[0], T_BYTES);
                    infer_expr(ctx, e->list.items[1], T_I64);
                    return e->tid = T_U64;
                }
                if (strcmp(fn, "wrappingAdd") == 0 || strcmp(fn, "wrappingSub") == 0 || strcmp(fn, "wrappingMul") == 0) {
                    int t0 = infer_expr(ctx, e->list.items[0], hint_tid);
                    infer_expr(ctx, e->list.items[1], t0);
                    return e->tid = t0;
                }
                if (strcmp(fn, "__vok_array_fill") == 0) {
                    if (hint_tid == T_BYTES) {
                        infer_expr(ctx, e->list.items[0], T_I64);
                        infer_expr(ctx, e->list.items[1], T_U64);
                        return e->tid = T_BYTES;
                    }
                    int elem = (hint_tid >= 0 && g_types[hint_tid].kind == TY_VEC) ? g_types[hint_tid].sub : infer_expr(ctx, e->list.items[1], T_UNKNOWN);
                    infer_expr(ctx, e->list.items[0], T_I64);
                    infer_expr(ctx, e->list.items[1], elem);
                    return e->tid = get_type(TY_VEC, elem);
                }
                if (strcmp(fn, "vok_sha256_blocks") == 0 || strcmp(fn, "vok_sdk_module_count") == 0
                    || strcmp(fn, "vok_sdk_module_name") == 0 || strcmp(fn, "vok_sdk_module_index") == 0
                    || strcmp(fn, "vok_sdk_table") == 0 || strcmp(fn, "vok_sdk_entry") == 0
                    || strcmp(fn, "vok_sdk_is_namespace") == 0 || strcmp(fn, "vok_sdk_role_matches") == 0
                    || strcmp(fn, "vok_sdk_namespaces_text") == 0 || strcmp(fn, "vok_sdk_namespaces_len") == 0) {
                    for (int i = 0; i < e->list.count; i++) infer_expr(ctx, e->list.items[i], T_UNKNOWN);
                    if (strcmp(fn, "vok_sdk_module_count") == 0 || strcmp(fn, "vok_sdk_module_index") == 0
                        || strcmp(fn, "vok_sdk_is_namespace") == 0 || strcmp(fn, "vok_sdk_role_matches") == 0
                        || strcmp(fn, "vok_sdk_namespaces_len") == 0) return e->tid = T_I64;
                    return e->tid = T_BYTES;
                }
                int sid = find_struct_in_mod(ctx->mod_idx, fn);
                if (sid >= 0) {
                    StructDef *sd = &g_structs[sid];
                    for (int i = 0; i < e->list.count && i < sd->field_count; i++) {
                        infer_expr(ctx, e->list.items[i], sd->field_tids[i]);
                    }
                    return e->tid = get_type(TY_STRUCT, sid);
                }
                FnSig *fs = find_fn(ctx->mod_idx, fn);
                if (fs) {
                    for (int i = 0; i < e->list.count && i < fs->param_count; i++) {
                        infer_expr(ctx, e->list.items[i], fs->param_tids[i]);
                    }
                    return e->tid = fs->ret_tid;
                }
                LocalArrow *la = find_local_arrow(fn);
                if (la) {
                    for (int i = 0; i < e->list.count && i < la->param_count; i++) {
                        infer_expr(ctx, e->list.items[i], la->param_tids[i]);
                    }
                    return e->tid = la->ret_tid;
                }
                fprintf(stderr, "%s:%d:%d: unknown function '%s'\n", g_mods[ctx->mod_idx].path, e->line, e->col, fn);
                exit(1);
            }
            return e->tid = T_I64;
        }
        default: return e->tid = T_I64;
    }
}

static void emit_bytes_lit(SB *out, const char *s, size_t n) {
    sb_puts(out, "vb_lit(\"");
    unsigned char prev = 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\\') sb_puts(out, "\\\\");
        else if (c == '"') sb_puts(out, "\\\"");
        else if (c == '\n') sb_puts(out, "\\n");
        else if (c == '\r') sb_puts(out, "\\r");
        else if (c == '\t') sb_puts(out, "\\t");
        else if (c == '?' && prev == '?') sb_puts(out, "\\?");
        else if (c >= 32 && c < 127) sb_putc(out, (char)c);
        else sb_printf(out, "\\x%02x", (unsigned)c);
        prev = c;
    }
    sb_printf(out, "\", %lldLL)", (long long)n);
}

static void emit_expr(SB *out, FnCtx *ctx, Node *e, int want_tid);

static bool is_alias_expr(Node *e) {
    if (!e) return false;
    switch (e->kind) {
        case NK_IDENT:
        case NK_FIELD:
        case NK_INDEX:
        case NK_UNWRAP:
        case NK_TERNARY:
            return true;
        default:
            return false;
    }
}

static bool has_side_effect_expr(Node *e) {
    if (!e) return false;
    switch (e->kind) {
        case NK_INT: case NK_UINT: case NK_FLOAT: case NK_BOOL:
        case NK_BYTES: case NK_STR: case NK_UNDEFINED: case NK_IDENT:
            return false;
        case NK_CALL:
            return true;
        default:
            if (has_side_effect_expr(e->a) || has_side_effect_expr(e->b) || has_side_effect_expr(e->c)) return true;
            for (int i = 0; i < e->list.count; i++) if (has_side_effect_expr(e->list.items[i])) return true;
            return false;
    }
}

static void emit_arg_cast(SB *out, FnCtx *ctx, Node *arg, int want_tid);

static void emit_cow_copy(SB *out, FnCtx *ctx, Node *rhs, int tid) {
    if (type_is_cow(tid) && is_alias_expr(rhs)) {
        sb_printf(out, "%s_dup(", tid == T_BYTES ? "vb" : type_c_name(tid));
        emit_arg_cast(out, ctx, rhs, tid);
        sb_putc(out, ')');
        return;
    }
    emit_arg_cast(out, ctx, rhs, tid);
}

static void emit_arg_cast(SB *out, FnCtx *ctx, Node *arg, int want_tid) {
    if (want_tid == T_VIEW_I64 && arg->tid == T_MVIEW_I64) {
        sb_puts(out, "vok_as_view_i64("); emit_expr(out, ctx, arg, arg->tid); sb_putc(out, ')');
        return;
    }
    if (want_tid == T_VIEW_U64 && arg->tid == T_MVIEW_U64) {
        sb_puts(out, "vok_as_view_u64("); emit_expr(out, ctx, arg, arg->tid); sb_putc(out, ')');
        return;
    }
    if (want_tid == T_VIEW_I64 && arg->tid >= 0 && g_types[arg->tid].kind == TY_VEC && g_types[arg->tid].sub == T_I64) {
        sb_puts(out, "({ vok_vec_t3 _vv = "); emit_expr(out, ctx, arg, arg->tid);
        sb_puts(out, "; (vok_view_i64){ _vv.data, _vv.len }; })");
        return;
    }
    if (want_tid >= 0 && g_types[want_tid].kind == TY_OPTION && arg->tid == g_types[want_tid].sub) {
        sb_printf(out, "(%s){ .some = true, .val = ", type_c_name(want_tid));
        emit_expr(out, ctx, arg, arg->tid);
        sb_puts(out, " }");
        return;
    }
    if (arg->tid >= 0 && g_types[arg->tid].kind == TY_OPTION && g_types[arg->tid].sub == want_tid) {
        sb_puts(out, "("); emit_expr(out, ctx, arg, arg->tid); sb_puts(out, ").val");
        return;
    }
    emit_expr(out, ctx, arg, want_tid);
}

static void emit_c_safe_ident(SB *out, const char *name) {
    /* Prefix identifiers that collide with C keywords or stdlib names */
    if (strcmp(name, "register")==0 || strcmp(name, "signed")==0 || strcmp(name, "unsigned")==0
        || strcmp(name, "auto")==0 || strcmp(name, "inline")==0 || strcmp(name, "restrict")==0
        || strcmp(name, "short")==0 || strcmp(name, "long")==0 || strcmp(name, "float")==0
        || strcmp(name, "double")==0 || strcmp(name, "char")==0 || strcmp(name, "int")==0
        || strcmp(name, "struct")==0 || strcmp(name, "union")==0 || strcmp(name, "enum")==0
        || strcmp(name, "static")==0 || strcmp(name, "extern")==0 || strcmp(name, "typedef")==0
        || strcmp(name, "sizeof")==0 || strcmp(name, "volatile")==0 || strcmp(name, "default")==0
        || strcmp(name, "index")==0 || strcmp(name, "link")==0 || strcmp(name, "free")==0
        || strcmp(name, "exit")==0 || strcmp(name, "div")==0 || strcmp(name, "main")==0
        || strcmp(name, "abs")==0 || strcmp(name, "bool")==0 || strcmp(name, "true")==0
        || strcmp(name, "false")==0) {
        sb_puts(out, "v_");
    }
    sb_puts(out, name);
}

static void emit_expr(SB *out, FnCtx *ctx, Node *e, int want_tid) {
    if (!e) return;
    switch (e->kind) {
        case NK_INT:
            if (want_tid == T_U64) sb_printf(out, "%lluULL", (unsigned long long)e->uval);
            else if (want_tid == T_F64) sb_printf(out, "(double)%lldLL", (long long)e->uval);
            else if (e->uval == 9223372036854775808ULL) sb_puts(out, "(-9223372036854775807LL - 1LL)");
            else sb_printf(out, "%lldLL", (long long)e->uval);
            return;
        case NK_UINT:
            sb_printf(out, "%lluULL", (unsigned long long)e->uval);
            return;
        case NK_FLOAT:
            sb_puts(out, e->name);
            return;
        case NK_BOOL:
            sb_puts(out, e->flag ? "true" : "false");
            return;
        case NK_BYTES:
        case NK_STR:
            emit_bytes_lit(out, e->name, e->slen);
            return;
        case NK_UNDEFINED: {
            int ot = (want_tid >= 0 && g_types[want_tid].kind == TY_OPTION) ? want_tid : e->tid;
            sb_printf(out, "(%s){ .some = false }", type_c_name(ot));
            return;
        }
        case NK_UNWRAP: {
            sb_puts(out, "("); emit_expr(out, ctx, e->a, e->a->tid); sb_puts(out, ").val");
            return;
        }
        case NK_IDENT: {
            VarBind *vb = ctx_find_var(ctx, e->name);
            if (vb) {
                if (vb->is_mut) { sb_puts(out, "(*"); sb_puts(out, vb->c_name); sb_putc(out, ')'); }
                else sb_puts(out, vb->c_name);
                return;
            }
            GlobalSig *gs = find_global(ctx->mod_idx, e->name);
            if (gs) {
                sb_printf(out, "m%d_", gs->mod_idx);
                emit_c_safe_ident(out, gs->name);
                return;
            }
            emit_c_safe_ident(out, e->name);
            return;
        }
        case NK_UNARY:
            if (strcmp(e->name, "-") == 0 && e->a->kind == NK_INT && e->a->uval == 9223372036854775808ULL) {
                sb_puts(out, "(-9223372036854775807LL - 1LL)");
                return;
            }
            sb_printf(out, "(%s ", e->name);
            emit_expr(out, ctx, e->a, e->a->tid);
            sb_putc(out, ')');
            return;
        case NK_BINARY: {
            const char *op = e->name;
            if ((strcmp(op, "===") == 0 || strcmp(op, "!==") == 0) && (e->a->tid == T_BYTES || e->b->tid == T_BYTES)) {
                sb_puts(out, strcmp(op, "!==") == 0 ? "!vb_eq(" : "vb_eq(");
                emit_expr(out, ctx, e->a, T_BYTES); sb_puts(out, ", ");
                emit_expr(out, ctx, e->b, T_BYTES); sb_putc(out, ')');
                return;
            }
            if ((strcmp(op, "===") == 0 || strcmp(op, "!==") == 0) && e->b->kind == NK_UNDEFINED) {
                sb_puts(out, strcmp(op, "!==") == 0 ? "(" : "!(");
                emit_expr(out, ctx, e->a, e->a->tid); sb_puts(out, ").some");
                return;
            }
            if ((strcmp(op, "===") == 0 || strcmp(op, "!==") == 0) && e->a->kind == NK_UNDEFINED) {
                sb_puts(out, strcmp(op, "!==") == 0 ? "(" : "!(");
                emit_expr(out, ctx, e->b, e->b->tid); sb_puts(out, ").some");
                return;
            }
            if ((strcmp(op, "<") == 0 || strcmp(op, "<=") == 0 || strcmp(op, ">") == 0 || strcmp(op, ">=") == 0)
                && (e->a->tid == T_BYTES || e->b->tid == T_BYTES)) {
                sb_puts(out, "(vb_cmp(");
                emit_expr(out, ctx, e->a, T_BYTES); sb_puts(out, ", ");
                emit_expr(out, ctx, e->b, T_BYTES);
                sb_printf(out, ") %s 0)", op);
                return;
            }
            if (strcmp(op, "+") == 0 && (e->a->tid == T_BYTES || e->b->tid == T_BYTES)) {
                sb_puts(out, "vb_cat(");
                emit_expr(out, ctx, e->a, T_BYTES); sb_puts(out, ", ");
                emit_expr(out, ctx, e->b, T_BYTES); sb_putc(out, ')');
                return;
            }
            if (strcmp(op, ">>>") == 0) {
                sb_puts(out, "vok_shr_u64((uint64_t)(");
                emit_expr(out, ctx, e->a, e->a->tid);
                sb_puts(out, "), (uint64_t)(");
                emit_expr(out, ctx, e->b, e->b->tid);
                sb_puts(out, "))");
                return;
            }
            if (strcmp(op, ">>") == 0) {
                if (e->a->tid == T_U64) sb_puts(out, "vok_shr_u64((uint64_t)(");
                else sb_puts(out, "vok_shr_i64((int64_t)(");
                emit_expr(out, ctx, e->a, e->a->tid);
                sb_puts(out, "), ");
                emit_expr(out, ctx, e->b, e->b->tid);
                sb_putc(out, ')');
                return;
            }
            if (strcmp(op, "<<") == 0) {
                sb_printf(out, "(%s)vok_shl_u64((uint64_t)(", type_c_name(e->tid));
                emit_expr(out, ctx, e->a, e->a->tid);
                sb_puts(out, "), (uint64_t)(");
                emit_expr(out, ctx, e->b, e->b->tid);
                sb_puts(out, "))");
                return;
            }
            const char *cop = strcmp(op, "===") == 0 ? "==" : strcmp(op, "!==") == 0 ? "!=" : op;
            if (strcmp(op, "&&") != 0 && strcmp(op, "||") != 0
                && has_side_effect_expr(e->a) && has_side_effect_expr(e->b)) {
                int id = ctx->tmp_id++;
                sb_printf(out, "({ %s _bl%d = ", type_c_name(e->a->tid), id);
                emit_expr(out, ctx, e->a, e->a->tid);
                sb_printf(out, "; %s _br%d = ", type_c_name(e->b->tid), id);
                emit_expr(out, ctx, e->b, e->b->tid);
                sb_printf(out, "; (_bl%d %s _br%d); })", id, cop, id);
                return;
            }
            sb_putc(out, '(');
            emit_expr(out, ctx, e->a, e->a->tid);
            sb_printf(out, " %s ", cop);
            emit_expr(out, ctx, e->b, e->b->tid);
            sb_putc(out, ')');
            return;
        }
        case NK_TERNARY:
            sb_putc(out, '(');
            emit_expr(out, ctx, e->a, T_BOOL);
            sb_puts(out, " ? ");
            emit_arg_cast(out, ctx, e->b, e->tid);
            sb_puts(out, " : ");
            emit_arg_cast(out, ctx, e->c, e->tid);
            sb_putc(out, ')');
            return;
        case NK_FIELD: {
            int ot = e->a->tid;
            if (ot >= 0 && g_types[ot].kind == TY_OPTION && strcmp(e->name, "some") != 0 && strcmp(e->name, "val") != 0) {
                sb_putc(out, '(');
                emit_expr(out, ctx, e->a, ot);
                sb_puts(out, ").val.");
                emit_c_safe_ident(out, e->name);
                return;
            }
            if (strcmp(e->name, "length") == 0 && (ot < 0 || g_types[ot].kind != TY_STRUCT)) {
                sb_putc(out, '(');
                emit_expr(out, ctx, e->a, ot);
                sb_puts(out, ").len");
                return;
            }
            sb_putc(out, '(');
            emit_expr(out, ctx, e->a, ot);
            sb_puts(out, ").");
            emit_c_safe_ident(out, e->name);
            return;
        }
        case NK_INDEX: {
            int ot = e->a->tid;
            if (ot == T_BYTES) {
                sb_puts(out, "vb_get("); emit_expr(out, ctx, e->a, ot); sb_puts(out, ", ");
                emit_expr(out, ctx, e->b, T_I64); sb_putc(out, ')');
                return;
            }
            if (g_types[ot].kind == TY_VEC) {
                sb_printf(out, "%s_get(", type_c_name(ot));
                emit_expr(out, ctx, e->a, ot); sb_puts(out, ", ");
                emit_expr(out, ctx, e->b, T_I64); sb_putc(out, ')');
                return;
            }
            sb_putc(out, '('); emit_expr(out, ctx, e->a, ot); sb_puts(out, ").data[");
            emit_expr(out, ctx, e->b, T_I64); sb_putc(out, ']');
            return;
        }
        case NK_ARRAY: {
            int vtid = e->tid;
            if (e->list.count == 0) {
                sb_printf(out, "%s_empty()", type_c_name(vtid));
                return;
            }
            sb_printf(out, "({ %s _av = %s_empty(); ", type_c_name(vtid), type_c_name(vtid));
            int elem = g_types[vtid].sub;
            for (int i = 0; i < e->list.count; i++) {
                Node *it = e->list.items[i];
                if (it->kind == NK_SPREAD) {
                    int id = ctx->tmp_id++;
                    sb_printf(out, "{ %s _sp%d = ", type_c_name(vtid), id);
                    emit_expr(out, ctx, it->a, vtid);
                    sb_printf(out, "; for (int64_t _si%d = 0; _si%d < _sp%d.len; _si%d++) %s_push(&_av, ",
                              id, id, id, id, type_c_name(vtid));
                    if (type_is_cow(elem)) sb_printf(out, "%s_dup(", elem == T_BYTES ? "vb" : type_c_name(elem));
                    sb_printf(out, "%s_get(_sp%d, _si%d)", type_c_name(vtid), id, id);
                    if (type_is_cow(elem)) sb_putc(out, ')');
                    sb_puts(out, "); } ");
                } else {
                    sb_printf(out, "%s_push(&_av, ", type_c_name(vtid));
                    emit_cow_copy(out, ctx, it, elem);
                    sb_puts(out, "); ");
                }
            }
            sb_puts(out, "_av; })");
            return;
        }
        case NK_RECORD: {
            int sid = g_types[e->tid].sub;
            bool has_spread = false;
            for (int i = 0; i < e->list.count; i++) if (e->list.items[i]->kind == NK_REC_SPREAD) has_spread = true;
            if (has_spread) {
                int id = ctx->tmp_id++;
                sb_printf(out, "({ S_%d _sr%d = {0}; ", sid, id);
                for (int i = 0; i < e->list.count; i++) {
                    Node *f = e->list.items[i];
                    if (f->kind == NK_REC_SPREAD) {
                        sb_printf(out, "_sr%d = ", id);
                        emit_expr(out, ctx, f->a, e->tid);
                        sb_puts(out, "; ");
                    } else {
                        sb_printf(out, "_sr%d.", id); emit_c_safe_ident(out, f->name); sb_puts(out, " = ");
                        int ft = struct_field_type(sid, f->name);
                        emit_cow_copy(out, ctx, f->a, ft);
                        sb_puts(out, "; ");
                    }
                }
                sb_printf(out, "_sr%d; })", id);
                return;
            }
            sb_printf(out, "(S_%d){ ", sid);
            for (int i = 0; i < e->list.count; i++) {
                Node *f = e->list.items[i];
                if (i > 0) sb_puts(out, ", ");
                sb_putc(out, '.'); emit_c_safe_ident(out, f->name); sb_puts(out, " = ");
                int ft = struct_field_type(sid, f->name);
                emit_cow_copy(out, ctx, f->a, ft);
            }
            sb_puts(out, " }");
            return;
        }
        case NK_CALL: {
            if (e->a->kind == NK_FIELD) {
                if (e->a->a->kind == NK_IDENT && strcmp(e->a->a->name, "Vec") == 0
                    && strcmp(e->a->name, "withCapacity") == 0) {
                    if (e->tid == T_BYTES) sb_puts(out, "vb_empty()");
                    else sb_printf(out, "%s_empty()", type_c_name(e->tid));
                    return;
                }
                if (e->a->a->kind == NK_IDENT && strcmp(e->a->a->name, "Option") == 0) {
                    int ot = e->tid;
                    int sub = g_types[ot].sub;
                    if (strcmp(e->a->name, "some") == 0) {
                        sb_printf(out, "(%s){ .some = true, .val = ", type_c_name(ot));
                        emit_arg_cast(out, ctx, e->list.items[0], sub);
                        sb_puts(out, " }");
                    } else {
                        sb_printf(out, "(%s){ .some = false }", type_c_name(ot));
                    }
                    return;
                }
                int ot = e->a->a->tid;
                if (strcmp(e->a->name, "push") == 0) {
                    if (e->a->a->kind == NK_INDEX && g_types[e->a->a->a->tid].kind == TY_VEC) {
                        int ovt = e->a->a->a->tid;
                        int ivt = ot;
                        sb_printf(out, "({ %s_unique(&(", type_c_name(ovt));
                        emit_expr(out, ctx, e->a->a->a, ovt);
                        sb_printf(out, "), (");
                        emit_expr(out, ctx, e->a->a->a, ovt);
                        sb_printf(out, ").len); %s_push(&(", type_c_name(ivt));
                        emit_expr(out, ctx, e->a->a->a, ovt);
                        sb_puts(out, ").data[");
                        emit_expr(out, ctx, e->a->a->b, T_I64);
                        sb_puts(out, "], ");
                        emit_cow_copy(out, ctx, e->list.items[0], g_types[ivt].sub);
                        sb_puts(out, "); })");
                        return;
                    }
                    if (ot == T_BYTES) sb_puts(out, "vb_push(&(");
                    else sb_printf(out, "%s_push(&(", type_c_name(ot));
                    emit_expr(out, ctx, e->a->a, ot);
                    sb_puts(out, "), ");
                    int elem = (ot == T_BYTES) ? T_U64 : g_types[ot].sub;
                    emit_cow_copy(out, ctx, e->list.items[0], elem);
                    sb_putc(out, ')');
                    return;
                }
                if (strcmp(e->a->name, "slice") == 0) {
                    if (ot == T_BYTES) sb_puts(out, "vb_slice(");
                    else sb_printf(out, "%s_slice(", type_c_name(ot));
                    emit_expr(out, ctx, e->a->a, ot); sb_puts(out, ", ");
                    emit_expr(out, ctx, e->list.items[0], T_I64); sb_puts(out, ", ");
                    emit_expr(out, ctx, e->list.items[1], T_I64); sb_putc(out, ')');
                    return;
                }
                if (strcmp(e->a->name, "startsWith") == 0) {
                    sb_puts(out, "vb_starts_with("); emit_expr(out, ctx, e->a->a, T_BYTES); sb_puts(out, ", ");
                    emit_expr(out, ctx, e->list.items[0], T_BYTES); sb_putc(out, ')'); return;
                }
                if (strcmp(e->a->name, "endsWith") == 0) {
                    sb_puts(out, "vb_ends_with("); emit_expr(out, ctx, e->a->a, T_BYTES); sb_puts(out, ", ");
                    emit_expr(out, ctx, e->list.items[0], T_BYTES); sb_putc(out, ')'); return;
                }
                if (strcmp(e->a->name, "includes") == 0) {
                    sb_puts(out, "(vb_index_of("); emit_expr(out, ctx, e->a->a, T_BYTES); sb_puts(out, ", ");
                    emit_expr(out, ctx, e->list.items[0], T_BYTES); sb_puts(out, ", 0LL) >= 0LL)"); return;
                }
                if (strcmp(e->a->name, "indexOf") == 0) {
                    sb_puts(out, "vb_index_of("); emit_expr(out, ctx, e->a->a, T_BYTES); sb_puts(out, ", ");
                    emit_expr(out, ctx, e->list.items[0], T_BYTES); sb_puts(out, ", ");
                    if (e->list.count > 1) emit_expr(out, ctx, e->list.items[1], T_I64);
                    else sb_puts(out, "0LL");
                    sb_putc(out, ')'); return;
                }
            }
            if (e->a->kind == NK_IDENT) {
                const char *fn = e->a->name;
                if (strcmp(fn, "i64") == 0) { sb_puts(out, "(int64_t)("); emit_expr(out, ctx, e->list.items[0], e->list.items[0]->tid); sb_putc(out, ')'); return; }
                if (strcmp(fn, "u64") == 0) { sb_puts(out, "(uint64_t)("); emit_expr(out, ctx, e->list.items[0], e->list.items[0]->tid); sb_putc(out, ')'); return; }
                if (strcmp(fn, "u8") == 0)  { sb_puts(out, "(uint8_t)("); emit_expr(out, ctx, e->list.items[0], e->list.items[0]->tid); sb_putc(out, ')'); return; }
                if (strcmp(fn, "i32") == 0) { sb_puts(out, "(int32_t)("); emit_expr(out, ctx, e->list.items[0], e->list.items[0]->tid); sb_putc(out, ')'); return; }
                if (strcmp(fn, "f64") == 0) { sb_puts(out, "(double)("); emit_expr(out, ctx, e->list.items[0], e->list.items[0]->tid); sb_putc(out, ')'); return; }
                if (strcmp(fn, "utf8") == 0) { emit_expr(out, ctx, e->list.items[0], T_BYTES); return; }
                if (strcmp(fn, "assert") == 0) {
                    sb_puts(out, "((void)(!(");
                    emit_expr(out, ctx, e->list.items[0], T_BOOL);
                    sb_printf(out, ") && (vok_trap(\"assert failed at line %d\"), 0)))", e->line);
                    return;
                }
                if (strcmp(fn, "trailingZeros") == 0) { sb_puts(out, "vok_ctz_u64((uint64_t)("); emit_expr(out, ctx, e->list.items[0], T_U64); sb_puts(out, "))"); return; }
                if (strcmp(fn, "leadingZeros") == 0)  { sb_puts(out, "vok_clz_u64((uint64_t)("); emit_expr(out, ctx, e->list.items[0], T_U64); sb_puts(out, "))"); return; }
                if (strcmp(fn, "popcount") == 0 || strcmp(fn, "countOnes") == 0) { sb_puts(out, "vok_popcount_u64((uint64_t)("); emit_expr(out, ctx, e->list.items[0], T_U64); sb_puts(out, "))"); return; }
                if (strcmp(fn, "min") == 0 || strcmp(fn, "max") == 0) {
                    const char *cmp = strcmp(fn, "min") == 0 ? "<" : ">";
                    sb_printf(out, "({ %s _ma = ", type_c_name(e->tid)); emit_expr(out, ctx, e->list.items[0], e->tid);
                    sb_printf(out, "; %s _mb = ", type_c_name(e->tid)); emit_expr(out, ctx, e->list.items[1], e->tid);
                    sb_printf(out, "; _ma %s _mb ? _ma : _mb; })", cmp);
                    return;
                }
                if (strcmp(fn, "abs") == 0) {
                    sb_printf(out, "({ %s _ab = ", type_c_name(e->tid)); emit_expr(out, ctx, e->list.items[0], e->tid);
                    sb_puts(out, "; _ab < 0 ? -_ab : _ab; })");
                    return;
                }
                if (strcmp(fn, "string") == 0) {
                    int at = e->list.items[0]->tid;
                    if (at == T_BYTES) { emit_expr(out, ctx, e->list.items[0], T_BYTES); return; }
                    if (at == T_U64) { sb_puts(out, "vb_from_u64("); emit_expr(out, ctx, e->list.items[0], T_U64); sb_putc(out, ')'); return; }
                    sb_puts(out, "vb_from_i64((int64_t)("); emit_expr(out, ctx, e->list.items[0], at); sb_puts(out, "))");
                    return;
                }
                if (strcmp(fn, "_read_u64") == 0) {
                    sb_puts(out, "vok_read_u64(");
                    emit_expr(out, ctx, e->list.items[0], T_BYTES); sb_puts(out, ", ");
                    emit_expr(out, ctx, e->list.items[1], T_I64); sb_putc(out, ')');
                    return;
                }
                if (strcmp(fn, "wrappingAdd") == 0 || strcmp(fn, "wrappingSub") == 0 || strcmp(fn, "wrappingMul") == 0) {
                    const char *op = strcmp(fn, "wrappingAdd") == 0 ? "add" : strcmp(fn, "wrappingSub") == 0 ? "sub" : "mul";
                    const char *suf = (e->tid == T_U64) ? "u64" : "i64";
                    sb_printf(out, "vok_wrap_%s_%s(", op, suf);
                    emit_expr(out, ctx, e->list.items[0], e->tid); sb_puts(out, ", ");
                    emit_expr(out, ctx, e->list.items[1], e->tid); sb_putc(out, ')');
                    return;
                }
                if (strcmp(fn, "__vok_array_fill") == 0) {
                    int vt = e->tid;
                    if (vt == T_BYTES) {
                        sb_puts(out, "vb_fill(");
                        emit_expr(out, ctx, e->list.items[0], T_I64); sb_puts(out, ", ");
                        emit_expr(out, ctx, e->list.items[1], T_U64); sb_putc(out, ')');
                        return;
                    }
                    int elem = g_types[vt].sub;
                    int id = ctx->tmp_id++;
                    sb_printf(out, "({ %s _fa%d = %s_empty(); int64_t _fn%d = ", type_c_name(vt), id, type_c_name(vt), id);
                    emit_expr(out, ctx, e->list.items[0], T_I64);
                    sb_printf(out, "; %s _fv%d = ", type_c_name(elem), id);
                    emit_arg_cast(out, ctx, e->list.items[1], elem);
                    sb_printf(out, "; for (int64_t _fi%d = 0; _fi%d < _fn%d; _fi%d++) %s_push(&_fa%d, ",
                              id, id, id, id, type_c_name(vt), id);
                    if (type_is_cow(elem)) sb_printf(out, "%s_dup(_fv%d)", elem == T_BYTES ? "vb" : type_c_name(elem), id);
                    else sb_printf(out, "_fv%d", id);
                    sb_printf(out, "); _fa%d; })", id);
                    return;
                }
                if (strcmp(fn, "vok_sha256_blocks") == 0 || strcmp(fn, "vok_sdk_module_count") == 0
                    || strcmp(fn, "vok_sdk_module_name") == 0 || strcmp(fn, "vok_sdk_module_index") == 0
                    || strcmp(fn, "vok_sdk_table") == 0 || strcmp(fn, "vok_sdk_entry") == 0
                    || strcmp(fn, "vok_sdk_is_namespace") == 0 || strcmp(fn, "vok_sdk_role_matches") == 0
                    || strcmp(fn, "vok_sdk_namespaces_text") == 0 || strcmp(fn, "vok_sdk_namespaces_len") == 0) {
                    sb_printf(out, "%s(", fn);
                    for (int i = 0; i < e->list.count; i++) {
                        if (i > 0) sb_puts(out, ", ");
                        emit_expr(out, ctx, e->list.items[i], e->list.items[i]->tid);
                    }
                    sb_putc(out, ')');
                    return;
                }
                int sid = find_struct_in_mod(ctx->mod_idx, fn);
                if (sid >= 0) {
                    StructDef *sd = &g_structs[sid];
                    sb_printf(out, "(S_%d){ ", sid);
                    for (int i = 0; i < e->list.count && i < sd->field_count; i++) {
                        if (i > 0) sb_puts(out, ", ");
                        sb_putc(out, '.'); emit_c_safe_ident(out, sd->field_names[i]); sb_puts(out, " = ");
                        emit_arg_cast(out, ctx, e->list.items[i], sd->field_tids[i]);
                    }
                    sb_puts(out, " }");
                    return;
                }
                FnSig *fs = find_fn(ctx->mod_idx, fn);
                if (!fs) {
                    LocalArrow *la = find_local_arrow(fn);
                    if (!la) { sb_puts(out, "0"); return; }
                    sb_printf(out, "%s(", la->c_name);
                    for (int i = 0; i < la->param_count; i++) {
                        if (i > 0) sb_puts(out, ", ");
                        emit_arg_cast(out, ctx, e->list.items[i], la->param_tids[i]);
                    }
                    sb_putc(out, ')');
                    return;
                }
                int call_fx = 0;
                for (int i = 0; i < fs->param_count; i++) {
                    Node *arg = (i < e->list.count) ? e->list.items[i] : fs->param_defaults[i];
                    if (has_side_effect_expr(arg)) call_fx++;
                }
                if (call_fx == 0) {
                    sb_printf(out, "m%d_", fs->mod_idx);
                    emit_c_safe_ident(out, fs->name);
                    sb_putc(out, '(');
                    for (int i = 0; i < fs->param_count; i++) {
                        if (i > 0) sb_puts(out, ", ");
                        Node *arg = (i < e->list.count) ? e->list.items[i] : fs->param_defaults[i];
                        if (i >= e->list.count) infer_expr(ctx, arg, fs->param_tids[i]);
                        if (fs->param_mut[i]) {
                            sb_puts(out, "&(");
                            emit_expr(out, ctx, arg, fs->param_tids[i]);
                            sb_putc(out, ')');
                        } else {
                            emit_arg_cast(out, ctx, arg, fs->param_tids[i]);
                        }
                    }
                    sb_putc(out, ')');
                    return;
                }
                int cid = ctx->tmp_id++;
                sb_puts(out, "({ ");
                for (int i = 0; i < fs->param_count; i++) {
                    Node *arg = (i < e->list.count) ? e->list.items[i] : fs->param_defaults[i];
                    if (i >= e->list.count) infer_expr(ctx, arg, fs->param_tids[i]);
                    if (fs->param_mut[i]) {
                        sb_printf(out, "%s *_ca%d_%d = &(", type_c_name(fs->param_tids[i]), cid, i);
                        emit_expr(out, ctx, arg, fs->param_tids[i]);
                        sb_puts(out, "); ");
                    } else {
                        sb_printf(out, "%s _ca%d_%d = ", type_c_name(fs->param_tids[i]), cid, i);
                        emit_arg_cast(out, ctx, arg, fs->param_tids[i]);
                        sb_puts(out, "; ");
                    }
                }
                sb_printf(out, "m%d_", fs->mod_idx);
                emit_c_safe_ident(out, fs->name);
                sb_putc(out, '(');
                for (int i = 0; i < fs->param_count; i++) {
                    if (i > 0) sb_puts(out, ", ");
                    sb_printf(out, "_ca%d_%d", cid, i);
                }
                sb_puts(out, "); })");
                return;
            }
            return;
        }
        default: return;
    }
}

static void emit_stmt(SB *out, FnCtx *ctx, Node *s, int indent) {
    if (!s) return;
    for (int i = 0; i < indent; i++) sb_puts(out, "  ");
    switch (s->kind) {
        case NK_BLOCK: {
            int saved = ctx->count;
            sb_puts(out, "{\n");
            for (int i = 0; i < s->list.count; i++) emit_stmt(out, ctx, s->list.items[i], indent + 1);
            for (int i = 0; i < indent; i++) sb_puts(out, "  ");
            sb_puts(out, "}\n");
            ctx->count = saved;
            return;
        }
        case NK_VAR: {
            int tid = s->a ? resolve_type(ctx->mod_idx, s->a) : T_UNKNOWN;
            int init_tid = s->b ? infer_expr(ctx, s->b, tid) : tid;
            if (tid == T_UNKNOWN) tid = init_tid;
            char cname[128];
            snprintf(cname, sizeof(cname), "l_%d_%s", ctx->tmp_id++, s->name);
            sb_printf(out, "%s %s", type_c_name(tid), cname);
            if (s->b) {
                sb_puts(out, " = ");
                emit_cow_copy(out, ctx, s->b, tid);
            } else {
                sb_puts(out, " = {0}");
            }
            sb_puts(out, ";\n");
            ctx_push_var(ctx, s->name, tid, false, false, cname);
            return;
        }
        case NK_ASSIGN: {
            int lt = infer_expr(ctx, s->a, T_UNKNOWN);
            infer_expr(ctx, s->b, lt);
            if (s->a->kind == NK_INDEX && s->a->a->tid == T_BYTES && strcmp(s->name, "=") == 0) {
                sb_puts(out, "vb_set(&("); emit_expr(out, ctx, s->a->a, T_BYTES); sb_puts(out, "), ");
                emit_expr(out, ctx, s->a->b, T_I64); sb_puts(out, ", ");
                emit_expr(out, ctx, s->b, T_U64); sb_puts(out, ");\n");
                return;
            }
            if (s->a->kind == NK_FIELD && s->a->a->kind == NK_INDEX
                && g_types[s->a->a->a->tid].kind == TY_VEC) {
                int vt = s->a->a->a->tid;
                sb_printf(out, "({ %s_unique(&(", type_c_name(vt)); emit_expr(out, ctx, s->a->a->a, vt);
                sb_puts(out, "), ("); emit_expr(out, ctx, s->a->a->a, vt);
                sb_puts(out, ").len); ("); emit_expr(out, ctx, s->a->a->a, vt);
                sb_puts(out, ").data["); emit_expr(out, ctx, s->a->a->b, T_I64);
                sb_puts(out, "]."); emit_c_safe_ident(out, s->a->name);
                sb_printf(out, " %s ", s->name);
                emit_arg_cast(out, ctx, s->b, lt);
                sb_puts(out, "; });\n");
                return;
            }
            if (s->a->kind == NK_INDEX && g_types[s->a->a->tid].kind == TY_VEC) {
                int vt = s->a->a->tid;
                int elem = g_types[vt].sub;
                sb_printf(out, "%s_set(&(", type_c_name(vt)); emit_expr(out, ctx, s->a->a, vt); sb_puts(out, "), ");
                emit_expr(out, ctx, s->a->b, T_I64); sb_puts(out, ", ");
                if (strcmp(s->name, "=") == 0) {
                    emit_arg_cast(out, ctx, s->b, elem);
                } else {
                    char op[4] = {0};
                    size_t ol = strlen(s->name);
                    if (ol > 1 && s->name[ol-1] == '=') { memcpy(op, s->name, ol - 1); op[ol-1] = '\0'; }
                    sb_printf(out, "(%s_get(", type_c_name(vt)); emit_expr(out, ctx, s->a->a, vt); sb_puts(out, ", ");
                    emit_expr(out, ctx, s->a->b, T_I64); sb_printf(out, ") %s (", op);
                    emit_arg_cast(out, ctx, s->b, elem); sb_puts(out, "))");
                }
                sb_puts(out, ");\n");
                return;
            }
            if (strcmp(s->name, "+=") == 0 && lt == T_BYTES) {
                emit_expr(out, ctx, s->a, lt);
                sb_puts(out, " = vb_cat(");
                emit_expr(out, ctx, s->a, lt);
                sb_puts(out, ", ");
                emit_expr(out, ctx, s->b, T_BYTES);
                sb_puts(out, ");\n");
                return;
            }
            if (strcmp(s->name, ">>>=") == 0) {
                emit_expr(out, ctx, s->a, lt); sb_puts(out, " = vok_shr_u64((uint64_t)(");
                emit_expr(out, ctx, s->a, lt); sb_puts(out, "), (uint64_t)(");
                emit_expr(out, ctx, s->b, T_U64); sb_puts(out, "));\n");
                return;
            }
            emit_expr(out, ctx, s->a, lt);
            sb_printf(out, " %s ", s->name);
            if (strcmp(s->name, "=") == 0) emit_cow_copy(out, ctx, s->b, lt);
            else emit_arg_cast(out, ctx, s->b, lt);
            sb_puts(out, ";\n");
            return;
        }
        case NK_EXPR_STMT:
            infer_expr(ctx, s->a, T_UNKNOWN);
            emit_expr(out, ctx, s->a, s->a->tid);
            sb_puts(out, ";\n");
            return;
        case NK_IF:
            infer_expr(ctx, s->a, T_BOOL);
            sb_puts(out, "if ("); emit_expr(out, ctx, s->a, T_BOOL); sb_puts(out, ") ");
            emit_stmt(out, ctx, s->b, indent);
            if (s->c) {
                for (int i = 0; i < indent; i++) sb_puts(out, "  ");
                sb_puts(out, "else ");
                emit_stmt(out, ctx, s->c, indent);
            }
            return;
        case NK_WHILE:
            infer_expr(ctx, s->a, T_BOOL);
            sb_puts(out, "while ("); emit_expr(out, ctx, s->a, T_BOOL); sb_puts(out, ") ");
            ctx->loop_depth++;
            emit_stmt(out, ctx, s->b, indent);
            ctx->loop_depth--;
            return;
        case NK_FOR_RANGE: {
            int saved = ctx->count;
            int id = ctx->tmp_id++;
            infer_expr(ctx, s->a, T_I64);
            infer_expr(ctx, s->b, T_I64);
            char vname[128], endname[128];
            snprintf(vname, sizeof(vname), "l_%d_%s", id, s->name);
            snprintf(endname, sizeof(endname), "_end_%d", id);
            sb_printf(out, "{ int64_t %s = ", endname);
            emit_expr(out, ctx, s->b, T_I64);
            sb_printf(out, "; for (int64_t %s = ", vname);
            emit_expr(out, ctx, s->a, T_I64);
            sb_printf(out, "; %s < %s; %s++) ", vname, endname, vname);
            ctx_push_var(ctx, s->name, T_I64, false, false, vname);
            ctx->loop_depth++;
            emit_stmt(out, ctx, s->c, indent);
            ctx->loop_depth--;
            for (int i = 0; i < indent; i++) sb_puts(out, "  ");
            sb_puts(out, "}\n");
            ctx->count = saved;
            return;
        }
        case NK_FOR_OF: {
            int saved = ctx->count;
            int id = ctx->tmp_id++;
            int it = infer_expr(ctx, s->a, T_UNKNOWN);
            int elem = (it == T_BYTES) ? T_U64 : g_types[it].sub;
            char cname[128], vname[128], idxname[128];
            snprintf(cname, sizeof(cname), "_col_%d", id);
            snprintf(vname, sizeof(vname), "l_%d_%s", id, s->name);
            snprintf(idxname, sizeof(idxname), "_idx_%d", id);
            sb_printf(out, "{ %s %s = ", type_c_name(it), cname);
            emit_expr(out, ctx, s->a, it);
            sb_printf(out, "; for (int64_t %s = 0; %s < %s.len; %s++) { %s %s = ",
                      idxname, idxname, cname, idxname, type_c_name(elem), vname);
            if (it == T_BYTES) sb_printf(out, "vb_get(%s, %s)", cname, idxname);
            else sb_printf(out, "%s_get(%s, %s)", type_c_name(it), cname, idxname);
            sb_puts(out, ";\n");
            ctx_push_var(ctx, s->name, elem, false, false, vname);
            ctx->loop_depth++;
            emit_stmt(out, ctx, s->b, indent + 1);
            ctx->loop_depth--;
            for (int i = 0; i < indent; i++) sb_puts(out, "  ");
            sb_puts(out, "} }\n");
            ctx->count = saved;
            return;
        }
        case NK_FOR: {
            int saved = ctx->count;
            sb_puts(out, "{\n");
            if (s->a) emit_stmt(out, ctx, s->a, indent + 1);
            for (int i = 0; i < indent + 1; i++) sb_puts(out, "  ");
            sb_puts(out, "for (; ");
            if (s->b) { infer_expr(ctx, s->b, T_BOOL); emit_expr(out, ctx, s->b, T_BOOL); }
            else sb_puts(out, "true");
            sb_puts(out, "; ");
            if (s->c) {
                if (s->c->kind == NK_ASSIGN) {
                    int lt = infer_expr(ctx, s->c->a, T_UNKNOWN);
                    infer_expr(ctx, s->c->b, lt);
                    if (s->c->a->kind == NK_INDEX && g_types[s->c->a->a->tid].kind == TY_VEC) {
                        int vt = s->c->a->a->tid;
                        int elem = g_types[vt].sub;
                        sb_printf(out, "%s_set(&(", type_c_name(vt)); emit_expr(out, ctx, s->c->a->a, vt); sb_puts(out, "), ");
                        emit_expr(out, ctx, s->c->a->b, T_I64); sb_puts(out, ", ");
                        emit_arg_cast(out, ctx, s->c->b, elem); sb_putc(out, ')');
                    } else {
                        emit_expr(out, ctx, s->c->a, lt);
                        sb_printf(out, " %s ", s->c->name);
                        emit_arg_cast(out, ctx, s->c->b, lt);
                    }
                } else {
                    infer_expr(ctx, s->c, T_UNKNOWN);
                    emit_expr(out, ctx, s->c, s->c->tid);
                }
            }
            sb_puts(out, ") {\n");
            ctx->loop_depth++;
            emit_stmt(out, ctx, s->d, indent + 2);
            ctx->loop_depth--;
            for (int i = 0; i < indent + 1; i++) sb_puts(out, "  ");
            sb_puts(out, "}\n");
            for (int i = 0; i < indent; i++) sb_puts(out, "  ");
            sb_puts(out, "}\n");
            ctx->count = saved;
            return;
        }
        case NK_SWITCH: {
            /* Emit switch as if/else-if chain grouping consecutive empty fallthrough cases */
            int id = ctx->tmp_id++;
            int st = infer_expr(ctx, s->a, T_UNKNOWN);
            char sname[64]; snprintf(sname, sizeof(sname), "_sw_%d", id);
            sb_printf(out, "{ %s %s = ", type_c_name(st), sname);
            emit_expr(out, ctx, s->a, st);
            sb_puts(out, ";\n");
            int saved_sw = ctx->switch_end_label;
            int saved_ld = ctx->loop_depth;
            ctx->switch_end_label = id + 1;
            ctx->loop_depth = 0;
            bool first = true;
            Node *def = NULL;
            for (int i = 0; i < s->list.count; i++) {
                Node *cs = s->list.items[i];
                if (cs->flag) { def = cs; continue; }
                int group_end = i;
                while (group_end < s->list.count && !s->list.items[group_end]->flag
                       && s->list.items[group_end]->list.count == 0) {
                    group_end++;
                }
                if (group_end < s->list.count && s->list.items[group_end]->flag) {
                    def = s->list.items[group_end];
                    i = group_end;
                    continue;
                }
                for (int j = 0; j < indent + 1; j++) sb_puts(out, "  ");
                sb_puts(out, first ? "if (" : "else if (");
                first = false;
                for (int g = i; g <= group_end && g < s->list.count; g++) {
                    Node *gc = s->list.items[g];
                    if (g > i) sb_puts(out, " || ");
                    infer_expr(ctx, gc->a, st);
                    if (st == T_BYTES) {
                        sb_printf(out, "vb_eq(%s, ", sname); emit_expr(out, ctx, gc->a, T_BYTES); sb_putc(out, ')');
                    } else {
                        sb_printf(out, "%s == ", sname); emit_expr(out, ctx, gc->a, st);
                    }
                }
                sb_puts(out, ") {\n");
                if (group_end < s->list.count) {
                    Node *bc = s->list.items[group_end];
                    for (int j = 0; j < bc->list.count; j++) emit_stmt(out, ctx, bc->list.items[j], indent + 2);
                }
                for (int j = 0; j < indent + 1; j++) sb_puts(out, "  ");
                sb_puts(out, "}\n");
                i = group_end;
            }
            if (def) {
                for (int j = 0; j < indent + 1; j++) sb_puts(out, "  ");
                sb_puts(out, first ? "{\n" : "else {\n");
                for (int j = 0; j < def->list.count; j++) emit_stmt(out, ctx, def->list.items[j], indent + 2);
                for (int j = 0; j < indent + 1; j++) sb_puts(out, "  ");
                sb_puts(out, "}\n");
            }
            ctx->switch_end_label = saved_sw;
            ctx->loop_depth = saved_ld;
            for (int j = 0; j < indent; j++) sb_puts(out, "  ");
            sb_printf(out, "_sw_end_%d: ;\n", id + 1);
            for (int j = 0; j < indent; j++) sb_puts(out, "  ");
            sb_puts(out, "}\n");
            return;
        }
        case NK_LOCAL_ARROW: {
            int rtid = s->a ? resolve_type(ctx->mod_idx, s->a) : T_BOOL;
            int aid = g_larrow_count++;
            if (g_larrow_count > g_larrow_cap) {
                g_larrow_cap = g_larrow_cap ? g_larrow_cap * 2 : 8;
                g_larrows = (LocalArrow *)xrealloc(g_larrows, (size_t)g_larrow_cap * sizeof(LocalArrow));
            }
            char cname[64];
            snprintf(cname, sizeof(cname), "vok_larrow_%d", aid);
            LocalArrow *la = &g_larrows[aid];
            la->name = xstrdup(s->name);
            la->c_name = xstrdup(cname);
            la->ret_tid = rtid;
            la->param_count = s->list.count;
            la->param_tids = (int *)xmalloc((size_t)la->param_count * sizeof(int));
            FnCtx actx = {0};
            actx.mod_idx = ctx->mod_idx;
            actx.ret_tid = rtid;
            sb_printf(&g_hoisted_fns, "static %s %s(", type_c_name(rtid), cname);
            for (int i = 0; i < s->list.count; i++) {
                if (i > 0) sb_puts(&g_hoisted_fns, ", ");
                Node *pm = s->list.items[i];
                int pt = resolve_type(ctx->mod_idx, pm->a);
                la->param_tids[i] = pt;
                char pn[128];
                snprintf(pn, sizeof(pn), "a_%d_%s", i, pm->name);
                sb_printf(&g_hoisted_fns, "%s %s", type_c_name(pt), pn);
                ctx_push_var(&actx, pm->name, pt, false, true, pn);
            }
            sb_puts(&g_hoisted_fns, ") { return ");
            infer_expr(&actx, s->b, rtid);
            emit_arg_cast(&g_hoisted_fns, &actx, s->b, rtid);
            sb_puts(&g_hoisted_fns, "; }\n");
            free(actx.vars);
            sb_puts(out, "/* hoisted arrow */\n");
            return;
        }
        case NK_RETURN:
            if (s->a) {
                infer_expr(ctx, s->a, ctx->ret_tid);
                sb_puts(out, "return ");
                emit_arg_cast(out, ctx, s->a, ctx->ret_tid);
                sb_puts(out, ";\n");
            } else {
                sb_puts(out, "return;\n");
            }
            return;
        case NK_BREAK:
            if (ctx->loop_depth == 0 && ctx->switch_end_label > 0) sb_printf(out, "goto _sw_end_%d;\n", ctx->switch_end_label);
            else sb_puts(out, "break;\n");
            return;
        case NK_CONTINUE: sb_puts(out, "continue;\n"); return;
        default:
            fprintf(stderr, "%s:%d:%d: unsupported stmt (kind=%d)\n",
                    g_mods[ctx->mod_idx].path, s->line, s->col, (int)s->kind);
            exit(1);
    }
}

static void emit_struct_topo(SB *out, int sid) {
    StructDef *sd = &g_structs[sid];
    if (sd->emitted) return;
    sd->emitted = true;
    for (int i = 0; i < sd->field_count; i++) {
        int ft = sd->field_tids[i];
        if (g_types[ft].kind == TY_STRUCT) emit_struct_topo(out, g_types[ft].sub);
        if (g_types[ft].kind == TY_VEC && !g_types[ft].emitted) {
            int et = g_types[ft].sub;
            if (g_types[et].kind == TY_STRUCT) emit_struct_topo(out, g_types[et].sub);
            g_types[ft].emitted = true;
            sb_printf(out, "VOK_VEC_DEFINE(%s, %s);\n", type_c_name(ft), type_c_name(et));
        }
    }
    sb_printf(out, "typedef struct S_%d {\n", sid);
    for (int i = 0; i < sd->field_count; i++) {
        sb_printf(out, "  %s ", type_c_name(sd->field_tids[i]));
        emit_c_safe_ident(out, sd->field_names[i]);
        sb_puts(out, ";\n");
    }
    sb_printf(out, "} S_%d;\n", sid);
}

int main(int argc, char **argv) {
    const char *manifest_path = NULL;
    const char *out_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (!manifest_path) manifest_path = argv[i];
    }
    if (!manifest_path || !out_path) {
        fprintf(stderr, "usage: stage0 <compiler/package.json> -o <stage1.c>\n");
        return 1;
    }

    init_builtin_types();
    Manifest mf = load_manifest(manifest_path);
    char *base_dir = dirname_of(manifest_path);
    g_mod_count = mf.count;
    g_mods = (Module *)xcalloc((size_t)g_mod_count, sizeof(Module));

    /* 1. Lex & parse every module */
    for (int i = 0; i < g_mod_count; i++) {
        g_mods[i].idx = i;
        g_mods[i].mod_name = mf.items[i].name;
        g_mods[i].path = join_path(base_dir, mf.items[i].path);
        size_t sz = 0;
        char *src = read_entire_file(g_mods[i].path, &sz);
        g_mods[i].lx = lex_file(g_mods[i].path, src, sz);
        Parser pr = { &g_mods[i].lx, 0 };
        while (peek(&pr, 0)->kind != TK_EOF) {
            if (accept_tok(&pr, TK_SEMI)) continue;
            nl_push(&g_mods[i].decls, parse_top_decl(&pr));
        }
    }
    fprintf(stderr, "stage0: parsed %d modules cleanly\n", g_mod_count);

    /* 2. Register structs, imports, re-exports */
    for (int i = 0; i < g_mod_count; i++) {
        Module *m = &g_mods[i];
        for (int j = 0; j < m->decls.count; j++) {
            Node *d = m->decls.items[j];
            if (d->kind == NK_TYPEDEF) {
                if (g_struct_count == g_struct_cap) {
                    g_struct_cap = g_struct_cap ? g_struct_cap * 2 : 64;
                    g_structs = (StructDef *)xrealloc(g_structs, (size_t)g_struct_cap * sizeof(StructDef));
                }
                StructDef *sd = &g_structs[g_struct_count];
                memset(sd, 0, sizeof(*sd));
                sd->name = d->name;
                sd->mod_idx = i;
                sd->struct_id = g_struct_count;
                sd->node = d;
                g_struct_count++;
            } else if (d->kind == NK_IMPORT || d->kind == NK_REEXPORT) {
                int target = find_mod(d->name);
                if (target < 0) {
                    fprintf(stderr, "%s:%d: unknown module '%s'\n", m->path, d->line, d->name);
                    return 1;
                }
                for (int k = 0; k < d->list.count; k++) {
                    Node *it = d->list.items[k];
                    const char *local = it->a ? it->a->name : it->name;
                    if (d->kind == NK_IMPORT) add_import(m, local, target, it->name);
                    else add_reexport(m, local, target, it->name);
                }
            }
        }
    }
    /* Resolve re-exports in imports */
    for (int i = 0; i < g_mod_count; i++) {
        Module *m = &g_mods[i];
        for (int j = 0; j < m->imp_count; j++) {
            int rm = m->imports[j].owner_mod;
            const char *ro = m->imports[j].orig_name;
            resolve_reexport(rm, ro, &rm, &ro, 0);
            m->imports[j].owner_mod = rm;
            m->imports[j].orig_name = xstrdup(ro);
        }
    }

    /* 3. Resolve struct fields */
    for (int i = 0; i < g_struct_count; i++) {
        StructDef *sd = &g_structs[i];
        sd->field_count = sd->node->list.count;
        sd->field_names = (char **)xmalloc((size_t)sd->field_count * sizeof(char *));
        sd->field_tids = (int *)xmalloc((size_t)sd->field_count * sizeof(int));
        for (int j = 0; j < sd->field_count; j++) {
            Node *f = sd->node->list.items[j];
            sd->field_names[j] = f->name;
            sd->field_tids[j] = resolve_type(sd->mod_idx, f->a);
        }
    }

    /* 4. Register function signatures and module globals */
    for (int i = 0; i < g_mod_count; i++) {
        Module *m = &g_mods[i];
        for (int j = 0; j < m->decls.count; j++) {
            Node *d = m->decls.items[j];
            if (d->kind == NK_FN) {
                if (m->fn_count == m->fn_cap) {
                    m->fn_cap = m->fn_cap ? m->fn_cap * 2 : 32;
                    m->fns = (FnSig *)xrealloc(m->fns, (size_t)m->fn_cap * sizeof(FnSig));
                }
                FnSig *fs = &m->fns[m->fn_count++];
                fs->name = d->name;
                fs->mod_idx = i;
                fs->node = d;
                fs->ret_tid = resolve_type(i, d->a);
                fs->param_count = d->list.count;
                fs->param_tids = (int *)xmalloc((size_t)fs->param_count * sizeof(int));
                fs->param_mut = (bool *)xmalloc((size_t)fs->param_count * sizeof(bool));
                fs->param_defaults = (Node **)xmalloc((size_t)fs->param_count * sizeof(Node *));
                for (int k = 0; k < fs->param_count; k++) {
                    Node *pm = d->list.items[k];
                    fs->param_tids[k] = resolve_type(i, pm->a);
                    fs->param_mut[k] = pm->flag;
                    fs->param_defaults[k] = pm->b;
                }
            } else if (d->kind == NK_VAR) {
                if (m->g_count == m->g_cap) {
                    m->g_cap = m->g_cap ? m->g_cap * 2 : 32;
                    m->globals = (GlobalSig *)xrealloc(m->globals, (size_t)m->g_cap * sizeof(GlobalSig));
                }
                GlobalSig *gs = &m->globals[m->g_count++];
                gs->name = d->name;
                gs->mod_idx = i;
                gs->is_let = d->flag;
                gs->node = d;
                gs->tid = d->a ? resolve_type(i, d->a) : T_UNKNOWN;
            }
        }
    }

    /* Infer untyped module globals */
    for (int i = 0; i < g_mod_count; i++) {
        Module *m = &g_mods[i];
        FnCtx ctx = {0}; ctx.mod_idx = i;
        for (int j = 0; j < m->g_count; j++) {
            if (m->globals[j].tid == T_UNKNOWN) {
                m->globals[j].tid = m->globals[j].node->b ? infer_expr(&ctx, m->globals[j].node->b, T_UNKNOWN) : T_I64;
            }
        }
    }

    /* 5. Emit C99 bodies into a separate buffer first so all Vec<T> types get registered */
    SB bodies = {0}, init_fn = {0}, decls = {0};
    sb_puts(&init_fn, "static bool vok_stage0_inited = false;\nstatic void vok_stage0_init(void) {\n  if (vok_stage0_inited) return;\n  vok_stage0_inited = true;\n");
    for (int i = 0; i < g_mod_count; i++) {
        Module *m = &g_mods[i];
        FnCtx gctx = {0}; gctx.mod_idx = i;
        for (int j = 0; j < m->g_count; j++) {
            GlobalSig *gs = &m->globals[j];
            sb_printf(&decls, "static %s m%d_", type_c_name(gs->tid), i);
            emit_c_safe_ident(&decls, gs->name);
            sb_puts(&decls, ";\n");
            if (gs->node->b) {
                infer_expr(&gctx, gs->node->b, gs->tid);
                sb_printf(&init_fn, "  m%d_", i);
                emit_c_safe_ident(&init_fn, gs->name);
                sb_puts(&init_fn, " = ");
                emit_arg_cast(&init_fn, &gctx, gs->node->b, gs->tid);
                sb_puts(&init_fn, ";\n");
            }
        }
        for (int j = 0; j < m->fn_count; j++) {
            FnSig *fs = &m->fns[j];
            /* Signature */
            SB sig = {0};
            sb_printf(&sig, "static %s m%d_", type_c_name(fs->ret_tid), i);
            emit_c_safe_ident(&sig, fs->name);
            sb_putc(&sig, '(');
            if (fs->param_count == 0) sb_puts(&sig, "void");
            FnCtx ctx = {0};
            ctx.mod_idx = i;
            ctx.ret_tid = fs->ret_tid;
            for (int k = 0; k < fs->param_count; k++) {
                if (k > 0) sb_puts(&sig, ", ");
                char pn[128];
                snprintf(pn, sizeof(pn), "p_%d_%s", k, fs->node->list.items[k]->name);
                sb_printf(&sig, "%s %s%s", type_c_name(fs->param_tids[k]), fs->param_mut[k] ? "*" : "", pn);
                ctx_push_var(&ctx, fs->node->list.items[k]->name, fs->param_tids[k], fs->param_mut[k], true, pn);
            }
            sb_putc(&sig, ')');
            sb_puts(&decls, sig.data);
            sb_puts(&decls, ";\n");
            sb_puts(&bodies, sig.data);
            sb_puts(&bodies, " {\n");
            for (int k = 0; k < fs->node->b->list.count; k++) {
                emit_stmt(&bodies, &ctx, fs->node->b->list.items[k], 1);
            }
            sb_puts(&bodies, "}\n\n");
            free(sig.data);
            free(ctx.vars);
        }
    }
    sb_puts(&init_fn, "}\n\n");

    /* 6. Assemble final C99 file */
    SB out = {0};
    sb_puts(&out, "/* Generated by bootstrap/stage0/stage0.c — do not edit. */\n#include \"rt.h\"\n\n");
    /* Structs + Vecs referenced by structs */
    for (int i = 0; i < g_struct_count; i++) emit_struct_topo(&out, i);
    /* Remaining Vec<T> and Option<T> monomorphizations (topological via simple repeat pass) */
    sb_puts(&out, "\n/* Vec and Option monomorphizations */\n");
    for (int pass = 0; pass < 4; pass++) {
        for (int i = 0; i < g_type_count; i++) {
            if (g_types[i].kind != TY_VEC || g_types[i].emitted) continue;
            int et = g_types[i].sub;
            if (g_types[et].kind == TY_VEC && !g_types[et].emitted) continue;
            g_types[i].emitted = true;
            sb_printf(&out, "VOK_VEC_DEFINE(%s, %s);\n", type_c_name(i), type_c_name(et));
        }
    }
    for (int i = 0; i < g_type_count; i++) {
        if (g_types[i].kind != TY_OPTION) continue;
        sb_printf(&out, "typedef struct { bool some; %s val; } %s;\n", type_c_name(g_types[i].sub), type_c_name(i));
    }
    sb_putc(&out, '\n');
    sb_putn(&out, decls.data, decls.len);
    sb_putc(&out, '\n');
    if (g_hoisted_fns.len > 0) {
        sb_putn(&out, g_hoisted_fns.data, g_hoisted_fns.len);
        sb_putc(&out, '\n');
    }
    sb_putn(&out, init_fn.data, init_fn.len);
    sb_putn(&out, bodies.data, bodies.len);

    /* Exported C ABI entry matching runtime/compiler.vok */
    sb_printf(&out,
        "int64_t vok_compiler_compile(\n"
        "    int64_t status, int64_t context, int64_t input, int64_t size,\n"
        "    int64_t workspace, int64_t words, int64_t output, int64_t output_words\n"
        ") {\n"
        "  (void)status; (void)context;\n"
        "  vok_stage0_init();\n"
        "  vok_bytes in = { (uint8_t *)(uintptr_t)input, size, -1, NULL };\n"
        "  vok_mview_i64 w = { (int64_t *)(uintptr_t)workspace, words };\n"
        "  vok_mview_u64 o = { (uint64_t *)(uintptr_t)output, output_words };\n"
        "  return m%d_compile(in, w, o);\n"
        "}\n", mf.entry_idx);

    FILE *of = fopen(out_path, "wb");
    if (!of) die("cannot open output file");
    fwrite(out.data, 1, out.len, of);
    fclose(of);
    fprintf(stderr, "stage0: emitted %s (%zu bytes, %d structs, %d types)\n",
            out_path, out.len, g_struct_count, g_type_count);
    return 0;
}
