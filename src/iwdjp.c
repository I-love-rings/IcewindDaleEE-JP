/* Icewind Dale: Enhanced Edition 日本語化パッチ（version.dll）
   1. lang\ja_JP\dialog.tlk と override の 2 ファイルを、あるように見せる（ゲームのフォルダには何も書かない）
   2. 起動時の言語が英語なら日本語にする
   3. 日本語フォントの字間を直す（字の左余白が 2 重に足されるのを 1 回にする）
   4. 折り返しに行頭・行末禁則を入れる */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;

/* ---------------------------------------------------------------- 文字の並べ方 */
typedef struct { int g, x; const u8 *p; } Rec;                     /* g: 字の番号、-1 行の見出し（x=行の幅）、-2 全体 */
typedef struct { int r0; u16 w, h; int r8, rc; int idx, xoff, yoff; float lsb; int adv; int sheet; u8 f28, f29, f2a, f2b; } Glyph;
typedef char glyph_size[sizeof(Glyph) == 0x2c ? 1 : -1];
typedef int    (*LAYOUT)(Rec *, int, int *, const u8 *, int, u8 *, int, int, int, int *, int *, int);
typedef Glyph *(*TABLE)(u8 *, int);
typedef int    (*INDEX)(u8 *, int);
typedef void   (*LOAD)(u8 *, int, int, Glyph *);
typedef int    (*KERN)(u8 *, int, int);
typedef u8     (*ISCOL)(int);
static LAYOUT o_layout; static LOAD o_load; static void (*o_draw)(u8 *, int, int); static TABLE e_table; static INDEX e_index; static KERN e_kern; static ISCOL e_iscol;

#ifdef IWDJP_TEST
static int g_plain;                                                 /* 試験：元の関数と同じ結果になるかを比べる */
#else
enum { g_plain = 0 };
#endif
static int is_jp(const u8 *f) { return f && f != (u8 *)(size_t)0xcdcdcdcd && !_strnicmp((const char *)f, "meiryo", 6); }

/* 左の余白（lsb）は、描くときに xoff として足されるので、送りでは要らない。
   幅を測るときの読み込みと、絵を作るときの読み込みの両方が書き込むので、どちらのあとでも 0 にする */
static void no_lsb(u8 *f, int c, Glyph *t) { if (is_jp(f) && !g_plain) { int g = e_index(f, c); if (g >= 0) t[g].lsb = 0; } }
static void my_load(u8 *f, int c, int size, Glyph *t) { o_load(f, c, size, t); no_lsb(f, c, t); }
static void my_draw(u8 *f, int c, int size) { o_draw(f, c, size); if (is_jp(f)) no_lsb(f, c, e_table(f, size)); }

static int in_set(const WCHAR *s, int c) { for (; *s; s++) if (*s == c) return 1; return 0; }
static int no_start(int c) {
    return in_set(L"、。，．・：；？！゛゜ヽヾゝゞ々ー）〕］｝〉》」』】〙〗〟’”»…‥―—–〜～%％‰℃°′″"
                  L"ぁぃぅぇぉっゃゅょゎゕゖァィゥェォッャュョヮヵヶㇰㇱㇲㇳㇴㇵㇶㇷㇸㇹㇺㇻㇼㇽㇾㇿ｡｣､･ｰ"
                  L")]},.:;!?/\u00a0", c);
}
static int no_end(int c) { return in_set(L"（〔［｛〈《「『【〘〖〝‘“«｢([{", c); }
static int wide(int c) { return c > 0x2000; }
/* a と b の間で行を分けてよいか（空白での改行は別に扱う） */
static int can_break(int a, int b) {
    if (g_plain || !a || a == ' ' || b == ' ' || (!wide(a) && !wide(b))) return 0;
    if (no_start(b) || no_end(a)) return 0;
    return 1;
}
static int decode(const u8 **pp) {                                  /* ゲームと同じ読み方 */
    const u8 *p = *pp; int c = *p, n;
    if (!c) return 0;
    if (c < 0x80) { *pp = p + 1; return c; }
    if ((c & 0xe0) == 0xc0) n = 1, c &= 0x1f; else if ((c & 0xf0) == 0xe0) n = 2, c &= 0xf; else if ((c & 0xf8) == 0xf0) n = 3, c &= 7;
    else { *pp = p + 1; return 0xffffffbf; }
    while (n--) { p++; if ((*p & 0xc0) != 0x80) return 0; c = c << 6 | (*p & 0x3f); }
    *pp = p + 1; return c;
}
static int code_len(const u8 *next) { return e_iscol(*next) ? 1 : next[0] == '0' && next[1] == 'x' ? 10 : 0; }   /* 「^」のあとの色指定の長さ */

static int my_layout(Rec *R, int maxrec, int *nrec, const u8 *s, int width, u8 *f, int size, int a8, int maxl, int *bot, int *ext, int drop) {
    if (!is_jp(f)) return o_layout(R, maxrec, nrec, s, width, f, size, a8, maxl, bot, ext, drop);
    Glyph *T = e_table(f, size); const float *m = *(float **)(f + 0xb8) + size * 5; float scale = m[4];
    int asc = (int)ceil((double)(m[2] - m[3] + m[1]));
    int n = 1, lines = 0, h = -1, brk = -1, spc = 0, prev = 0, skip = 0, skiplen = 0, after = 0, i, j;
    R[0].g = -2; R[0].x = 0; R[0].p = 0; ext[0] = ext[1] = 0; *bot = 0;
#define STATS(G) do { int v = (G)->yoff + asc + (G)->h; if (*bot < v) *bot = v; v = (G)->yoff < 0 ? -(G)->yoff : (G)->yoff; \
        if (v > ext[0] && lines < 2) ext[0] = v; v = -((G)->yoff + (G)->h); if (v < ext[1]) ext[1] = v; } while (0)
#define CLOSE() do { if (R[0].x < R[h].x) R[0].x = R[h].x; } while (0)
    while (n < maxrec) {
        const u8 *p = s; int c = decode(&s), g, k; Glyph *G;
        if (h < 0) {
            if (maxl && lines == maxl) { *nrec = n; return lines; }
            h = n++; lines++; R[h].g = -1; R[h].x = 0; R[h].p = 0; brk = -1; prev = 0;
        }
        if (!c) break;
        if (c == '\n') { CLOSE(); h = -1; continue; }
        g = e_index(f, c); if (g < 0) continue;
        G = T + g; if (G->idx == -1) my_load(f, c, size, T);
        i = n++; R[i].g = g; R[i].x = R[h].x; R[i].p = p;
        if (c == '^' && (k = code_len(s))) { skip = skiplen = k; continue; }
        if (skip) { if (!--skip) after = 1; continue; }
        k = i - h;
        if (after) {
            if (k != skiplen + 1) { int q = R[i - skiplen - 2].g; if (q != -1) R[h].x += (int)(e_kern(f, T[q].idx, G->idx) * scale + G->lsb); }
            after = 0;
        } else if (k == 1) { R[h].x = (int)(G->lsb > 0 ? G->lsb : 0); if (G->xoff < 0) R[h].x -= G->xoff; }
        else R[h].x += (int)(e_kern(f, T[R[i - 1].g].idx, G->idx) * scale + G->lsb);
        R[i].x = R[h].x; R[h].x += G->adv; STATS(G);
        if (c == ' ') brk = i, spc = 1; else if (can_break(prev, c)) brk = i, spc = 0;
        prev = c;
        if (R[h].x <= width && !(drop && lines > 1 && R[h].x > width - 60)) continue;
        if (brk < 0) { if (!wide(c) || k == 1) continue; brk = i; spc = 0; }
        /* brk の所で行を分ける */
        R[h].x = R[brk].x;
        if (maxl && maxl == lines) break;
        CLOSE(); lines++; *bot = 0; ext[1] = 0;
        if (!spc) { for (j = n; j > brk; j--) R[j] = R[j - 1]; n++; i++; }
        h = brk; R[h].g = -1; R[h].x = 0; R[h].p = 0; brk = -1;
        if (h < i) {
            int dx = R[h + 1].x, pc = 0;
            for (j = h + 1; j <= i; j++) R[j].x -= dx;
            for (j = h + 1; j <= i; j++) {
                const u8 *q = R[j].p; int cc = decode(&q), l;
                if (cc == '^' && (l = code_len(q))) { j += l; continue; }
                STATS(T + R[j].g);
                if (j > h + 1) { if (cc == ' ') brk = j, spc = 1; else if (can_break(pc, cc)) brk = j, spc = 0; }
                pc = cc;
            }
            R[h].x = R[i].x + G->adv;
        } else prev = 0;
    }
    if (h >= 0) CLOSE();
    *nrec = n; return lines;
}

/* ---------------------------------------------------------------- 起動時の言語 */
typedef char *(*GETOPT)(const char *, const char *, const char *, char *, int);
static GETOPT o_getopt;
static char *my_getopt(const char *sec, const char *key, const char *def, char *out, int cap) {
    char *r = o_getopt(sec, key, def, out, cap);
    if (sec && key && out && cap >= 6 && !strcmp(sec, "Language") && !strcmp(key, "Text") && (!*out || !_stricmp(out, "en_US"))) memcpy(out, "ja_JP", 6);
    return r;
}

/* ---------------------------------------------------------------- 仮想ファイル */
static HMODULE g_self; static WCHAR g_dir[MAX_PATH]; static int g_dirlen;   /* ゲームのフォルダ（末尾の \ を除く） */
static SRWLOCK g_lock = SRWLOCK_INIT;
typedef struct { const WCHAR *dir, *name; int res; u8 *data; DWORD size; WCHAR tmp[MAX_PATH]; HANDLE keep; } VFile;
static VFile VF[] = { {L"lang\\ja_JP", L"dialog.tlk", 1}, {L"override", L"L_ja_JP.lua", 2}, {L"override", L"M_JAJP.lua", 3} };
#define NVF ((int)(sizeof VF / sizeof *VF))
static HANDLE (WINAPI *r_create)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE) = CreateFileW;
static HANDLE (WINAPI *r_first)(LPCWSTR, LPWIN32_FIND_DATAW) = FindFirstFileW;
static BOOL   (WINAPI *r_next)(HANDLE, LPWIN32_FIND_DATAW) = FindNextFileW;
static BOOL   (WINAPI *r_fclose)(HANDLE) = FindClose;
static DWORD  (WINAPI *r_attr)(LPCWSTR) = GetFileAttributesW;

static u8 *resource(int id, DWORD *size) {
    HRSRC r = FindResourceW(g_self, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)); HGLOBAL h = r ? LoadResource(g_self, r) : 0;
    *size = r ? SizeofResource(g_self, r) : 0; return h ? LockResource(h) : 0;
}
/* ゲームの英語版 dialog.tlk に訳を重ねる */
static u8 *make_tlk(DWORD *out) {
    WCHAR p[MAX_PATH + 40]; DWORD jn, sz, got, i; u8 *J = resource(1, &jn), *E = 0, *D = 0; HANDLE h; u32 *t, n, cnt, pool, pos;
    if (!J || jn < 16 || memcmp(J, "IWJ1", 4)) return 0;
    wsprintfW(p, L"%s\\lang\\en_US\\dialog.tlk", g_dir);
    h = r_create(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return 0;
    sz = GetFileSize(h, 0); if (sz != INVALID_FILE_SIZE && sz > 18) E = HeapAlloc(GetProcessHeap(), 0, sz);
    if (!E || !ReadFile(h, E, sz, &got, 0) || got != sz) { CloseHandle(h); goto bad; }
    CloseHandle(h);
    cnt = ((u32 *)J)[1]; pool = ((u32 *)J)[2]; t = (u32 *)(J + 16); memcpy(&n, E + 10, 4); memcpy(&pos, E + 14, 4);
    if (memcmp(E, "TLK V1  ", 8) || 18 + (ULONGLONG)n * 26 > sz || pos > sz || 16 + (ULONGLONG)cnt * 12 + pool > jn) goto bad;
    if (!(D = HeapAlloc(GetProcessHeap(), 0, sz + pool))) goto bad;
    memcpy(D, E, sz); memcpy(D + sz, J + 16 + cnt * 12, pool);
    for (i = 0; i < cnt; i++) {
        u32 id = t[i * 3], off = sz - pos + t[i * 3 + 1], len = t[i * 3 + 2]; u8 *e = D + 18 + (size_t)id * 26;
        if (id >= n || (ULONGLONG)t[i * 3 + 1] + len > pool) continue;
        memcpy(e + 18, &off, 4); memcpy(e + 22, &len, 4);
    }
    *out = sz + pool;
bad: if (E) HeapFree(GetProcessHeap(), 0, E);
    return D;
}
static int prepare(VFile *v) {                                      /* 中身を用意する（1 回だけ） */
    AcquireSRWLockExclusive(&g_lock);
    if (!v->data) v->data = v->res == 1 ? make_tlk(&v->size) : resource(v->res, &v->size);
    ReleaseSRWLockExclusive(&g_lock); return v->data != 0;
}
/* 本物のハンドルが要るので、閉じると自動で消える一時ファイルに書く */
static int materialize(VFile *v) {
    int ok; if (!prepare(v)) return 0;
    AcquireSRWLockExclusive(&g_lock);
    if (!v->keep) {
        WCHAR d[MAX_PATH]; DWORD w; HANDLE h = INVALID_HANDLE_VALUE;
        if (GetTempPathW(MAX_PATH, d) && GetTempFileNameW(d, L"iwj", 0, v->tmp))
            h = r_create(v->tmp, GENERIC_READ | GENERIC_WRITE | DELETE, 7, 0, OPEN_EXISTING, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, 0);
        if (h != INVALID_HANDLE_VALUE) { if (WriteFile(h, v->data, v->size, &w, 0) && w == v->size) v->keep = h; else CloseHandle(h); }
    }
    ok = v->keep != 0; ReleaseSRWLockExclusive(&g_lock); return ok;
}
/* ゲームのフォルダからの相対パスにする（外なら 0） */
static const WCHAR *relative(LPCWSTR p, WCHAR *buf) {
    DWORD n = p ? GetFullPathNameW(p, 600, buf, 0) : 0;
    if (!n || n >= 600 || (int)n <= g_dirlen || _wcsnicmp(buf, g_dir, g_dirlen) || buf[g_dirlen] != '\\') return 0;
    return buf + g_dirlen + 1;
}
static VFile *find_virtual(LPCWSTR p) {
    WCHAR b[600]; const WCHAR *r = relative(p, b); int i, n;
    if (r) for (i = 0; i < NVF; i++) {
        n = lstrlenW(VF[i].dir);
        if (!_wcsnicmp(r, VF[i].dir, n) && r[n] == '\\' && !_wcsicmp(r + n + 1, VF[i].name)) return r_attr(p) == INVALID_FILE_ATTRIBUTES ? VF + i : 0;   /* 本物があれば本物を使う */
    }
    return 0;
}
static HANDLE WINAPI my_create(LPCWSTR p, DWORD acc, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD fl, HANDLE t) {
    if (disp == OPEN_EXISTING && !(acc & (GENERIC_WRITE | GENERIC_ALL))) {
        VFile *v = find_virtual(p);
        if (v && materialize(v)) return r_create(v->tmp, acc, 7, sa, OPEN_EXISTING, fl, t);
    }
    return r_create(p, acc, sh, sa, disp, fl, t);
}
static DWORD WINAPI my_attr(LPCWSTR p) {
    DWORD a = r_attr(p), e = GetLastError(); WCHAR b[600]; const WCHAR *r;
    if (a != INVALID_FILE_ATTRIBUTES) return a;
    if (find_virtual(p)) return FILE_ATTRIBUTE_ARCHIVE;
    if ((r = relative(p, b)) && (!_wcsicmp(r, L"lang\\ja_JP") || !_wcsicmp(r, L"override"))) return FILE_ATTRIBUTE_DIRECTORY;
    SetLastError(e); return a;
}
typedef struct { int used; HANDLE real; int extra[NVF + 1], n, pos; } VFind;    /* extra: VF の番号、-1 は ja_JP フォルダ */
static VFind FD[32];
static void fill(int x, LPWIN32_FIND_DATAW d) {
    memset(d, 0, sizeof *d);
    if (x < 0) { d->dwFileAttributes = FILE_ATTRIBUTE_DIRECTORY; lstrcpyW(d->cFileName, L"ja_JP"); }
    else { d->dwFileAttributes = FILE_ATTRIBUTE_ARCHIVE; lstrcpyW(d->cFileName, VF[x].name); if (prepare(VF + x)) d->nFileSizeLow = VF[x].size; }
}
static int on_disk(const WCHAR *dir, const WCHAR *name) { WCHAR p[MAX_PATH + 60]; wsprintfW(p, L"%s\\%s\\%s", g_dir, dir, name); return r_attr(p) != INVALID_FILE_ATTRIBUTES; }
static int match(const WCHAR *w, const WCHAR *n) {                  /* * と ? だけの照合。「*.*」は全部 */
    if (!lstrcmpW(w, L"*.*")) return 1;
    for (; *w; w++, n++) {
        if (*w == '*') { for (w++;; n++) { if (match(w, n)) return 1; if (!*n) return 0; } }
        if (!*n || (*w != '?' && CharUpperW((LPWSTR)(size_t)*w) != CharUpperW((LPWSTR)(size_t)*n))) return 0;
    }
    return !*n;
}
static HANDLE WINAPI my_first(LPCWSTR p, LPWIN32_FIND_DATAW d) {
    WCHAR b[600]; const WCHAR *r = relative(p, b); HANDLE h; int ex[NVF + 1], n = 0, i, k;
    if (r) {
        for (k = lstrlenW(r); k && r[k - 1] != '\\'; k--);
        if (k) {
            const WCHAR *name = r + k;
            b[(r - b) + k - 1] = 0;                                 /* r はフォルダだけになる */
            if (!_wcsicmp(r, L"lang") && match(name, L"ja_JP") && !on_disk(L"lang", L"ja_JP")) ex[n++] = -1;
            for (i = 0; i < NVF; i++) if (!_wcsicmp(r, VF[i].dir) && match(name, VF[i].name) && !on_disk(VF[i].dir, VF[i].name)) ex[n++] = i;
        }
    }
    h = r_first(p, d); if (!n) return h;
    AcquireSRWLockExclusive(&g_lock);
    for (i = 0; i < 32 && FD[i].used; i++);
    if (i < 32) FD[i].used = 1;
    ReleaseSRWLockExclusive(&g_lock);
    if (i == 32) return h;
    FD[i].real = h; FD[i].n = n; FD[i].pos = 0; memcpy(FD[i].extra, ex, sizeof ex);
    if (h == INVALID_HANDLE_VALUE) fill(ex[FD[i].pos++], d);
    SetLastError(0); return (HANDLE)&FD[i];
}
static VFind *mine(HANDLE h) { return (VFind *)h >= FD && (VFind *)h < FD + 32 ? (VFind *)h : 0; }
static BOOL WINAPI my_next(HANDLE h, LPWIN32_FIND_DATAW d) {
    VFind *v = mine(h); if (!v) return r_next(h, d);
    if (v->real != INVALID_HANDLE_VALUE) { if (r_next(v->real, d)) return TRUE; r_fclose(v->real); v->real = INVALID_HANDLE_VALUE; }
    if (v->pos < v->n) { fill(v->extra[v->pos++], d); return TRUE; }
    SetLastError(ERROR_NO_MORE_FILES); return FALSE;
}
static BOOL WINAPI my_fclose(HANDLE h) {
    VFind *v = mine(h); if (!v) return r_fclose(h);
    if (v->real != INVALID_HANDLE_VALUE) r_fclose(v->real);
    v->used = 0; return TRUE;
}

/* ---------------------------------------------------------------- 組み込み */
static void hook_iat(u8 *m, const char *name, void *to) {
    IMAGE_NT_HEADERS *nt = (void *)(m + ((IMAGE_DOS_HEADER *)m)->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR *d = (void *)(m + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA *o, *t; if (_stricmp((char *)m + d->Name, "KERNEL32.dll") || !d->OriginalFirstThunk) continue;
        for (o = (void *)(m + d->OriginalFirstThunk), t = (void *)(m + d->FirstThunk); o->u1.AddressOfData; o++, t++)
            if (!IMAGE_SNAP_BY_ORDINAL(o->u1.Ordinal) && !strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(m + o->u1.AddressOfData))->Name, name)) {
                DWORD old; VirtualProtect(t, 8, PAGE_READWRITE, &old); t->u1.Function = (ULONGLONG)to; VirtualProtect(t, 8, old, &old);
            }
    }
}
/* パターン（-1 は何でもよい）に合う関数を探す。1 か所だけのときに限る */
static u8 *search(u8 *m, const short *pat, int n) {
    IMAGE_NT_HEADERS *nt = (void *)(m + ((IMAGE_DOS_HEADER *)m)->e_lfanew); IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    u8 *p = m + s->VirtualAddress, *e = p + s->Misc.VirtualSize - n, *hit = 0; int i;
    for (; p < e; p++) { if (*p != pat[0]) continue; for (i = 1; i < n && (pat[i] < 0 || p[i] == pat[i]); i++); if (i == n) { if (hit) return 0; hit = p; } }
    return hit;
}
static void jump(u8 *p, void *to) { static const u8 j[6] = {0xff, 0x25}; memcpy(p, j, 6); memcpy(p + 6, &to, 8); }   /* jmp [rip+0] */
/* 先頭の n バイト（命令の切れ目、位置に依存しない命令だけ）を退避して飛び先を変える */
static void *detour(u8 *p, int n, void *to) {
    DWORD old; u8 *t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); if (!t) return 0;
    memcpy(t, p, n); jump(t + n, p + n); VirtualProtect(t, 64, PAGE_EXECUTE_READ, &old);
    if (!VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memset(p, 0xcc, n); return t;
}
static void arm(u8 *p, int n, void *to) { DWORD old; jump(p, to); VirtualProtect(p, n, PAGE_EXECUTE_READ, &old); FlushInstructionCache(GetCurrentProcess(), p, n); }
static void *callee(u8 *p) { int d; if (*p != 0xe8) return 0; memcpy(&d, p + 1, 4); return p + 5 + d; }
static const short PL[] = {0x4c,0x89,0x4c,0x24,0x20,0x4c,0x89,0x44,0x24,0x18,0x89,0x54,0x24,0x10,0x48,0x89,0x4c,0x24,0x08,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x83,0xec,0x78,
                           0x48,0x8b,0x84,0x24,0x10,0x01,0x00,0x00,0x33,0xc9};
static const short PG[] = {0x48,0x89,0x5c,0x24,0x18,0x55,0x57,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x83,0xec,0x40,0x49,0x8b,0xe9,0x41,0x8b,0xd8,0x8b,0xfa,0x4c,0x8b,0xe9,0xe8};
static const short PD[] = {0x40,0x53,0x55,0x56,0x57,0x41,0x57,0x48,0x83,0xec,0x70,0x49,0x63,0xd8,0x8b,0xea,0x48,0x8b,0xf1,0xe8,-1,-1,-1,-1,0x8b,0xd3,0x4c,0x63,0xf8,0x48,0x8b,0xce,0xe8};
static const short PO[] = {0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x49,0x8b,0xf9,0x49,0x8b,0xd8,0xe8,-1,-1,-1,-1,0x4c,0x63,0x44,0x24,0x50,0x48,0x85,0xc0};
#define N(a) ((int)(sizeof a / sizeof *a))
static int install_text(u8 *m) {
    u8 *l = search(m, PL, N(PL)), *g = search(m, PG, N(PG)), *r = search(m, PD, N(PD)); if (!l || !g || !r) return 0;
    e_table = callee(l + 0x7a); e_index = callee(l + 0x1ff); e_iscol = callee(l + 0x272); e_kern = callee(l + 0x379);
    if (!e_table || !e_index || !e_iscol || !e_kern || callee(l + 0x22e) != g || callee(g + 28) != (void *)e_index || callee(r + 19) != (void *)e_index || callee(r + 32) != (void *)e_table) return 0;
    if (!(o_load = detour(g, 17, 0))) return 0;
    arm(g, 17, my_load);
    if (!(o_draw = detour(r, 14, 0))) return 0;
    arm(r, 14, my_draw);
    if (!(o_layout = detour(l, 14, 0))) return 0;
    arm(l, 14, my_layout); return 1;
}
static int install_lang(u8 *m) {
    u8 *o = search(m, PO, N(PO)); if (!o || !(o_getopt = detour(o, 16, 0))) return 0;
    arm(o, 16, my_getopt); return 1;
}
static void install_files(u8 *m) {
    hook_iat(m, "CreateFileW", my_create); hook_iat(m, "GetFileAttributesW", my_attr); hook_iat(m, "FindFirstFileW", my_first);
    hook_iat(m, "FindNextFileW", my_next); hook_iat(m, "FindClose", my_fclose);
}
static int set_dir(const WCHAR *exe) { int i; lstrcpynW(g_dir, exe, MAX_PATH); for (i = lstrlenW(g_dir); i && g_dir[i] != '\\'; i--); g_dir[i] = 0; return g_dirlen = i; }

#ifndef IWDJP_TEST
void proxy_init(void);
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) {
    if (why == DLL_PROCESS_ATTACH) {
        WCHAR p[MAX_PATH]; u8 *m = (u8 *)GetModuleHandleW(0); int i;
        g_self = h; DisableThreadLibraryCalls(h); proxy_init();
        GetModuleFileNameW(0, p, MAX_PATH); if (!set_dir(p)) return TRUE;
        for (i = g_dirlen + 1; p[i]; i++);
        if (_wcsicmp(p + g_dirlen + 1, L"icewind.exe")) return TRUE;  /* ほかのプログラムでは転送だけ */
        install_files(m); install_lang(m); install_text(m);
    }
    return TRUE;
}
#endif
