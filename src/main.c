/* qnx-port-check - find Linux-only code that needs work before it runs on QNX 8.0.
 *
 * Plain C99 + POSIX only, so the same source builds with gcc on Linux and
 * with qcc on QNX (qcc -V gcc_ntox86_64 / gcc_ntoaarch64le).
 *
 * Licensed under the Apache License 2.0 (see LICENSE).
 */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "rules.h"

#define VERSION "0.1.0"
#define MAX_LINE 8192

typedef struct {
    int files, findings, errors, warns, infos;
    int json, first_json;
    qpc_sev min_sev;
} state_t;

static const char *sev_name(qpc_sev s) {
    return s == SEV_ERROR ? "error" : s == SEV_WARN ? "warn" : "info";
}

static int ends_with(const char *s, const char *suf) {
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

static int is_source(const char *n) {
    static const char *ext[] = {".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx"};
    for (size_t i = 0; i < sizeof ext / sizeof *ext; i++)
        if (ends_with(n, ext[i])) return 1;
    return 0;
}

static int is_buildfile(const char *n) {
    const char *base = strrchr(n, '/');
    base = base ? base + 1 : n;
    return strcmp(base, "CMakeLists.txt") == 0 || strcmp(base, "Makefile") == 0 ||
           strcmp(base, "GNUmakefile") == 0 || ends_with(base, ".cmake") ||
           ends_with(base, ".mk") || ends_with(base, ".mak");
}

static void json_str(const char *s) {
    putchar('"');
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') { putchar('\\'); putchar(*s); }
        else if (*s == '\n') fputs("\\n", stdout);
        else if ((unsigned char)*s < 0x20) printf("\\u%04x", *s);
        else putchar(*s);
    }
    putchar('"');
}

static void report(state_t *st, const char *path, int line, int col, qpc_sev sev,
                   const char *id, const char *title, const char *fix, const char *doc) {
    if (sev < st->min_sev) return;
    st->findings++;
    if (sev == SEV_ERROR) st->errors++;
    else if (sev == SEV_WARN) st->warns++;
    else st->infos++;

    if (st->json) {
        if (!st->first_json) puts(",");
        st->first_json = 0;
        fputs("  {\"file\":", stdout); json_str(path);
        printf(",\"line\":%d,\"column\":%d,\"severity\":\"%s\",\"rule\":\"%s\",\"message\":",
               line, col, sev_name(sev), id);
        json_str(title);
        fputs(",\"fix\":", stdout); json_str(fix);
        fputs(",\"doc\":", stdout); json_str(doc);
        fputs("}", stdout);
    } else {
        printf("%s:%d:%d: %s [%s] %s\n    fix: %s\n    doc: %s\n",
               path, line, col, sev_name(sev), id, title, fix, doc);
    }
}

static int is_ident(int c) { return isalnum((unsigned char)c) || c == '_'; }

/* Blank out comments and string/char literals so we never flag them.
 * `in_block` remembers an open block comment across lines. */
static void strip_line(char *s, int *in_block) {
    size_t n = strlen(s);
    for (size_t i = 0; i < n; i++) {
        if (*in_block) {
            if (s[i] == '*' && i + 1 < n && s[i + 1] == '/') {
                s[i] = s[i + 1] = ' '; i++; *in_block = 0;
            } else if (s[i] != '\n') s[i] = ' ';
            continue;
        }
        if (s[i] == '/' && i + 1 < n && s[i + 1] == '*') {
            s[i] = s[i + 1] = ' '; i++; *in_block = 1; continue;
        }
        if (s[i] == '/' && i + 1 < n && s[i + 1] == '/') {
            for (; i < n && s[i] != '\n'; i++) s[i] = ' ';
            break;
        }
        if (s[i] == '"' || s[i] == '\'') {
            char q = s[i++];
            while (i < n && s[i] != q && s[i] != '\n') {
                if (s[i] == '\\' && i + 1 < n) s[i++] = ' ';
                s[i++] = ' ';
            }
        }
    }
}

static void scan_source(state_t *st, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "qnx-port-check: cannot open %s: %s\n", path, strerror(errno)); return; }
    st->files++;
    char line[MAX_LINE];
    int in_block = 0, lineno = 0;
    while (fgets(line, sizeof line, f)) {
        lineno++;
        strip_line(line, &in_block);
        for (int r = 0; r < QPC_NRULES; r++) {
            const qpc_rule *ru = &QPC_RULES[r];
            size_t tl = strlen(ru->token);
            for (const char *p = line; (p = strstr(p, ru->token)) != NULL; p += tl) {
                int before_ok = (p == line) || !is_ident(p[-1]);
                const char *a = p + tl;
                int after_ok = !is_ident(*a);
                if (!before_ok || !after_ok) continue;
                if (ru->needs_call) {
                    while (*a == ' ' || *a == '\t') a++;
                    if (*a != '(') continue;
                }
                report(st, path, lineno, (int)(p - line) + 1, ru->sev, ru->id, ru->title,
                       ru->fix, ru->doc);
            }
        }
    }
    fclose(f);
}

/* C++11 / C++14 are discontinued in QNX SDP 8.0 (C++17 and C++20 only). */
static void scan_buildfile(state_t *st, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    st->files++;
    char line[MAX_LINE];
    int lineno = 0;
    while (fgets(line, sizeof line, f)) {
        lineno++;
        const char *hit = NULL;
        const char *p;
        if ((p = strstr(line, "-std=c++11")) || (p = strstr(line, "-std=gnu++11")) ||
            (p = strstr(line, "-std=c++0x")) || (p = strstr(line, "-std=c++14")) ||
            (p = strstr(line, "-std=gnu++14")) || (p = strstr(line, "-std=c++1y")))
            hit = p;
        else if ((p = strstr(line, "CMAKE_CXX_STANDARD"))) {
            const char *q = p + strlen("CMAKE_CXX_STANDARD");
            while (*q == ' ' || *q == '\t') q++;
            if (!strncmp(q, "11", 2) || !strncmp(q, "14", 2)) hit = p;
        }
        if (hit && line[0] != '#')
            report(st, path, lineno, (int)(hit - line) + 1, SEV_ERROR, QPC_CXX_ID,
                   "C++11 and C++14 are discontinued in QNX SDP 8.0",
                   "Move to C++17 or C++20 (libc++).", QPC_CXX_DOC);
    }
    fclose(f);
}

static void walk(state_t *st, const char *path) {
    struct stat sb;
    if (stat(path, &sb) != 0) { fprintf(stderr, "qnx-port-check: %s: %s\n", path, strerror(errno)); return; }
    if (S_ISREG(sb.st_mode)) {
        if (is_source(path)) scan_source(st, path);
        else if (is_buildfile(path)) scan_buildfile(st, path);
        return;
    }
    if (!S_ISDIR(sb.st_mode)) return;
    DIR *d = opendir(path);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;                 /* .git, .., etc. */
        if (!strcmp(e->d_name, "node_modules") || !strcmp(e->d_name, "build")) continue;
        char child[4096];
        if (snprintf(child, sizeof child, "%s/%s", path, e->d_name) >= (int)sizeof child) continue;
        walk(st, child);
    }
    closedir(d);
}

static void usage(void) {
    puts("qnx-port-check " VERSION " - find Linux-only code that needs work for QNX 8.0\n\n"
         "usage: qnx-port-check [--json] [--min-severity info|warn|error] PATH...\n\n"
         "exit status: 0 = nothing blocking, 1 = at least one error, 2 = bad usage\n"
         "rules are taken from QNX's published porting and migration docs.");
}

int main(int argc, char **argv) {
    state_t st = {0};
    st.first_json = 1;
    st.min_sev = SEV_INFO;
    int i = 1, nroots = 0;
    for (; i < argc; i++) {
        if (!strcmp(argv[i], "--json")) st.json = 1;
        else if (!strcmp(argv[i], "--version")) { puts(VERSION); return 0; }
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { usage(); return 0; }
        else if (!strcmp(argv[i], "--min-severity") && i + 1 < argc) {
            const char *v = argv[++i];
            if (!strcmp(v, "info")) st.min_sev = SEV_INFO;
            else if (!strcmp(v, "warn")) st.min_sev = SEV_WARN;
            else if (!strcmp(v, "error")) st.min_sev = SEV_ERROR;
            else { usage(); return 2; }
        } else if (argv[i][0] == '-') { usage(); return 2; }
        else break;
    }
    if (i >= argc) { usage(); return 2; }

    if (st.json) puts("[");
    for (; i < argc; i++) { walk(&st, argv[i]); nroots++; }
    if (st.json) {
        puts("\n]");
    } else {
        printf("\nscanned %d file(s): %d error(s), %d warning(s), %d note(s)\n", st.files,
               st.errors, st.warns, st.infos);
        puts(st.errors ? "result: NOT ready - fix the errors above before building on QNX 8.0"
             : st.warns ? "result: builds likely, but review the warnings (behaviour differs on QNX)"
                        : "result: nothing found by the documented rules (not a guarantee it runs)");
    }
    return st.errors ? 1 : 0;
}
