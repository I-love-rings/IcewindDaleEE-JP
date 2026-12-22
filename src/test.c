/* ゲームを起動せずに試す：test.exe icewind.exe meiryo.ttf 入力(NUL 区切り) 出力 幅 大きさ 種類(o=元のまま n=自作だが禁則も字間の直しもなし p=パッチ e=元の関数＋字間の直しだけ b=絵を作るときの直しだけ外す) */
#define IWDJP_TEST
#include "iwdjp.c"
#include <stdlib.h>
static u8 *slurp(const WCHAR *p, DWORD *n) { HANDLE h = CreateFileW(p, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0); DWORD g; u8 *b; if (h == INVALID_HANDLE_VALUE) { printf("open? %ls\n", p); exit(1); } *n = GetFileSize(h, 0); b = calloc(1, *n + 4); ReadFile(h, b, *n, &g, 0); CloseHandle(h); return b; }
static u32 be(const u8 *p) { return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; } static int b2(const u8 *p) { return p[0] << 8 | p[1]; } static int s2(const u8 *p) { return (short)b2(p); }
static u8 iscol(int c) { return c == '-' || (c >= 'A' && c <= 'Z'); }
static int nolog(void) { return 0; }
static void put(size_t a, void *f) { DWORD o; VirtualProtect((void *)a, 14, PAGE_EXECUTE_READWRITE, &o); jump((u8 *)a, f); }
static u8 *mkfont(u8 *ttf, const char *name, int size) {
    u8 *f = calloc(1, 0x40050), *t = ttf; int i, n = b2(ttf + 4), tag; u32 off[8] = {0}; const char *T[] = {"cmap", "loca", "head", "glyf", "hhea", "hmtx", "kern", "maxp"};
    for (i = 0; i < n; i++) for (tag = 0; tag < 8; tag++) if (!memcmp(ttf + 12 + 16 * i, T[tag], 4)) off[tag] = be(ttf + 12 + 16 * i + 8);
    strcpy((char *)f, name);
    int ng = b2(ttf + off[7] + 4), im = 0; for (i = 0; i < b2(ttf + off[0] + 2); i++) { u8 *r = ttf + off[0] + 4 + 8 * i; if (b2(r) == 3 && (b2(r + 2) == 1 || b2(r + 2) == 10)) im = off[0] + be(r + 4); }
    *(u8 **)(f + 0x50) = t; *(int *)(f + 0x5c) = ng; *(int *)(f + 0x60) = off[1]; *(int *)(f + 0x64) = off[2]; *(int *)(f + 0x68) = off[3]; *(int *)(f + 0x6c) = off[4]; *(int *)(f + 0x70) = off[5]; *(int *)(f + 0x74) = off[6]; *(int *)(f + 0x78) = im; *(int *)(f + 0x7c) = b2(ttf + off[2] + 50);
    *(int *)(f + 0xa4) = 80; *(void **)(f + 0xa8) = calloc(80 * (size_t)ng, 0x2c); *(void **)(f + 0xb0) = calloc(81, 4); float *m = calloc(80 * 5, 4); *(void **)(f + 0xb8) = m;
    for (i = 0; i < 80; i++) { int a = s2(ttf + off[4] + 4), d = s2(ttf + off[4] + 6), g = s2(ttf + off[4] + 8); float s = (float)(i * 4 / 3) / (a - d); m[i * 5 + 1] = g * s; m[i * 5 + 2] = a * s; m[i * 5 + 3] = d * s; m[i * 5 + 4] = s; }
    for (i = 0; i < 0x7fed; i++) *(int *)(f + 0xd8 + i * 8) = -1;
    u8 *k = calloc(ng, 16); for (i = 0; i < ng; i++) *(int *)(k + i * 16) = -1; *(u8 **)(f + 0x40040) = k; return f;
}
/* 文字の絵もゲームのコードに作らせて、画面と同じ位置に置く */
static u8 g_sheet[16][1024 * 1024], *g_font, g_canvas[2000 * 1200];
static int tex(void) { return 1; } static void nop(void) {}
static void upload(int x, int y, int w, int h, u8 *p) { int i, s = *(int *)(g_font + 0x9c); for (i = 0; i < h; i++) memcpy(g_sheet[s] + (y + i) * 1024 + x, p + i * w, w); }
int wmain(int c, WCHAR **v) {
    if (c == 3) {                                                   /* 仮想ファイル：test.exe files ゲームのフォルダ */
        WCHAR p[600]; WIN32_FIND_DATAW d; HANDLE h, h2, m; DWORD g; int i; FILE *o; g_self = LoadLibraryExW(L"version.dll.test", 0, LOAD_LIBRARY_AS_DATAFILE); printf("dll %d\n", g_self != 0);
        wsprintfW(p, L"%s\\icewind.exe", v[2]); set_dir(p);
        const WCHAR *pats[] = {L"lang/*.*", L"/lang/*.*", L"override/*.*", L"lang/ja_JP/dialog.tlk", L"lang/ja_JP/override/*.*", L"lang/en_US/dialog.tlk", L"data/*.*", L"override/*.lua", L"override/m_*.lua", L"override/*.2da"};
        for (i = 0; i < 10; i++) { wsprintfW(p, L"%s/%s", v[2], pats[i]); h = my_first(p, &d); printf("[%ls]", pats[i]); if (h == INVALID_HANDLE_VALUE) { printf(" なし %lu\n", GetLastError()); continue; } do printf(" %ls(%lx,%lu)", d.cFileName, d.dwFileAttributes, d.nFileSizeLow); while (my_next(h, &d)); printf(" / 終わり %lu\n", GetLastError()); my_fclose(h); }
        const WCHAR *fs[] = {L"lang/ja_JP/dialog.tlk", L"override/L_ja_JP.lua", L"OVERRIDE/m_jajp.LUA"};
        for (i = 0; i < 3; i++) {
            wsprintfW(p, L"%s/%s", v[2], fs[i]); h = my_create(p, GENERIC_READ, 1, 0, 3, 0x80, 0); h2 = my_create(p, GENERIC_READ, 0, 0, 3, 0x80, 0); m = CreateFileMappingA(h, 0, PAGE_WRITECOPY, 0, 0, 0); u8 *q = MapViewOfFile(m, FILE_MAP_COPY, 0, 0, 0); g = GetFileSize(h, 0);
            printf("%ls 開けた %d %d 写像 %d 大きさ %lu 属性 %lx\n", fs[i], h != INVALID_HANDLE_VALUE, h2 != INVALID_HANDLE_VALUE, q != 0, g, my_attr(p)); wsprintfW(p, L"vf%d.bin", i); o = _wfopen(p, L"wb"); fwrite(q, 1, g, o); fclose(o); printf("  一時 %ls\n", VF[i].tmp);
        }
        wsprintfW(p, L"%s/lang/ja_JP/x.txt", v[2]); printf("ない物 %d\n", my_create(p, GENERIC_READ, 1, 0, 3, 0, 0) == INVALID_HANDLE_VALUE);
        return 0;
    }
    DWORD tn, in; u8 *x = (u8 *)LoadLibraryExW(v[1], 0, DONT_RESOLVE_DLL_REFERENCES), *ttf, *s, *e; if (x != (u8 *)0x140000000) { printf("base %p %lu\n", x, GetLastError()); return 1; }
    put(0x140442210, iscol); put(0x140447fa0, nolog); put(0x140502678, malloc); put(0x1404fdab8, free);
    ttf = slurp(v[2], &tn); s = slurp(v[3], &in); int width = _wtoi(v[5]), size = _wtoi(v[6]), kind = v[7][0];
    LAYOUT L = (LAYOUT)0x140447470; if (kind == 'n') g_plain = 1; if (kind != 'o') { int a = install_lang(x), b = install_text(x); if (!a || !b) { printf("組み込み失敗 %d %d\n", a, b); return 1; } if (kind == 'e') L = o_layout; if (kind == 'b') put(0x1404401f0, o_draw); }
    u8 *f = mkfont(ttf, c > 8 && v[8][0] == 'X' ? "OTHER" : "MEIRYO", size); FILE *o = _wfopen(v[4], L"wb"); Rec *R = malloc(0x40010 * sizeof(Rec)); static double t0, t1; LARGE_INTEGER q0, q1, fr; QueryPerformanceFrequency(&fr);
    if (c > 11) {                                                   /* 12 個目の引数があると、描いたあとの画面を 2000x1200 の画像で出す */
        int n, bot, ext[2], i, y = 4, y0, pass; g_font = f; put(0x140137130, tex); put(0x1401370d0, nop); put(0x140137340, upload);
        *(void **)(f + 0x80) = malloc(16 * 12); memset(*(void **)(f + 0x80), 0xff, 16 * 12); ((void (*)(u8 *))0x1404409c0)(f);
        for (e = s; e < s + in; e += strlen((char *)e) + 1) {
            for (pass = 0; pass < 3; pass++) {
                const float *m = *(float **)(f + 0xb8) + size * 5; Glyph *T = ((TABLE)0x140441bb0)(f, size);
                L(R, 0x40000, &n, e, width, f, size, 0, 0, &bot, ext, 0);
                for (i = 0; i < n; i++) if (R[i].g >= 0) { const u8 *q = R[i].p; int cp = decode(&q); ((void (*)(u8 *, int, int))0x1404401f0)(f, cp, size); }
                if (pass < 2) continue;
                y0 = y; int asc = (int)ceil(m[2]);
                for (i = 1; i < n; i++) {
                    if (R[i].g == -1) { y0 = y; y += (int)ceil((double)(m[2] - m[3] + m[1])); continue; }
                    Glyph *G = T + R[i].g; int gx = G->r8 & 0xffff, gy = G->r8 >> 16 & 0xffff, a, b;
                    if (R[i].p[0] == ' ' || R[i].p[0] == 0xc2) continue;
                    for (b = 0; b < G->h; b++) for (a = 0; a < G->w; a++) { int X = 4 + R[i].x + G->xoff + a, Y = y0 + asc + G->yoff + b; u8 v = g_sheet[G->sheet][(gy + b) * 1024 + gx + a]; if (X >= 0 && X < 2000 && Y >= 0 && Y < 1200 && v > g_canvas[Y * 2000 + X]) g_canvas[Y * 2000 + X] = v; }
                }
            }
            y += 10;
        }
        fwrite(g_canvas, 1, sizeof g_canvas, o); fclose(o); return 0;
    }
    int round, cnt = 0, r = 0; Glyph *T;
    for (round = 0; round < 2; round++) { cnt = 0; QueryPerformanceCounter(&q0);
      for (e = s; e < s + in; e += strlen((char *)e) + 1) { int n = 0, bot = 0, ext[2] = {0}, i; r = L(R, 0x40000, &n, e, width, f, size, 0, c > 9 ? _wtoi(v[9]) : 0, &bot, ext, c > 10); cnt++;
        if (round) continue;
        T = ((Glyph *(*)(u8 *, int))0x140441bb0)(f, size); int hd[6] = {n, r, bot, ext[0], ext[1], R[0].x}; fwrite(hd, 4, 6, o);
        for (i = 0; i < n; i++) { int y[4] = {R[i].g, R[i].x, R[i].p ? (int)(R[i].p - e) : -1, R[i].g >= 0 ? T[R[i].g].xoff | T[R[i].g].adv << 16 : 0}; fwrite(y, 4, 4, o); } }
      QueryPerformanceCounter(&q1); *(round ? &t1 : &t0) = (q1.QuadPart - q0.QuadPart) * 1000.0 / fr.QuadPart; }
    fclose(o); printf("%c 文 %d、2 回目 %.0f ms\n", kind, cnt, t1); return 0;
}
