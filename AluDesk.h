/* ============================================================================
   AluDesk.h  —  AluOS 데스크톱 셸 (Desktop Shell)
   상단 메뉴 막대 · 바탕화면 아이콘 · 위젯(시계/달력/메모) · Dock · 앱 서랍 ·
   창 관리자(Window Manager) · 기본 앱(파일/터미널/문서/메모/계산기/설정/작업 관리자/뱀 게임)

   사용법 (bootx64.c):
       #define ALUOS_IMPLEMENTATION
       #include "AluOS.h"
       #define ALUHTML_IMPLEMENTATION      // (선택) 넣으면 Cracker Browser 가 HTML 을 그림
       #define ALUHTML_NO_VIEWER
       #include "AluHTML.h"
       #include "AluDesk.h"

       OS_INIT(1280, 800)
           FONT("\\EFI\\CarriOS\\Font\\kr.ttf");
           Desk_Init(SystemTable);
       OS_LOOP()
           Desk_Frame();
       OS_RENDER()

   내 앱 추가:
       void my_app(int x, int y, int w, int h) { Alu_DrawString(x+20, y+20, "안녕", 0xFF202020, 18); }
       ...  Desk_Init(SystemTable);  Desk_AddApp("내 앱", 0xFFEF4444, my_app);

   배경화면 사진: \AluOS\wallpaper.bmp (24/32비트 BMP) 를 넣으면 설정 > 배경화면 에 나타납니다.
   한/영 전환: F2 (또는 상단 막대의 A/한 단추)
   ============================================================================ */
#ifndef ALU_DESK_H
#define ALU_DESK_H

#if defined(_MSC_VER) && !defined(__clang__)
  #include <intrin.h>
  #define DK_RDTSC() __rdtsc()
#else
  #define DK_RDTSC() __builtin_ia32_rdtsc()
#endif

#define DK_SCAN_ESC 0x17

/* ───────────── 기본 상태 ───────────── */
static EFI_ST* dk_st = 0;
static int dk_W = 1024, dk_H = 768;
static u32* dk_wall = 0;     /* 배경화면 */
static u32* dk_blur = 0;     /* 흐린 배경화면 (유리 효과용) */
static int dk_wall_id = 0;
static int dk_has_bmp = 0;
static u32 dk_accent = 0xFF3B82F6;
static u64 dk_tpm = 1000000; /* TSC tick / ms */
static u64 dk_now = 0, dk_boot_ms = 0;
static int dk_kr = 0;        /* 한글 입력 */
static int dk_bar_light = 0, dk_wid_light = 0;  /* 배경이 밝은지 (글자색 결정) */
static int dk_fps = 0, dk_fcount = 0; static u64 dk_fps_t = 0;
static u64 dk_mem_mb = 0;
static char dk_fw[64] = "UEFI";

static u64 dk_ms(void) { return DK_RDTSC() / dk_tpm; }

/* ───────────── 수학 ───────────── */
static float dk_abs(float v) { return v < 0 ? -v : v; }
static float dk_cl(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static float dk_sqrt(float x) {
    if (x <= 0) return 0;
    union { float f; u32 i; } u; u.f = x; u.i = 0x5f3759dfU - (u.i >> 1);
    float y = u.f; y = y * (1.5f - 0.5f * x * y * y); y = y * (1.5f - 0.5f * x * y * y); y = y * (1.5f - 0.5f * x * y * y);
    return x * y;
}
static float dk_sin(float x) {
    const float PI = 3.14159265f, TP = 6.28318531f;
    x = x - TP * (float)(int)(x / TP);
    if (x > PI) x -= TP; if (x < -PI) x += TP;
    float y = 1.27323954f * x - 0.405284735f * x * dk_abs(x);
    return 0.225f * (y * dk_abs(y) - y) + y;
}
static float dk_cos(float x) { return dk_sin(x + 1.57079633f); }
static u32 dk_rng = 12345;
static u32 dk_rand(void) { dk_rng = dk_rng * 1664525U + 1013904223U; return dk_rng >> 8; }
static u32 dk_hash(u32 x, u32 y) { u32 h = x * 374761393U + y * 668265263U; h = (h ^ (h >> 13)) * 1274126177U; return h ^ (h >> 16); }

/* ───────────── 문자열 ───────────── */
static int  dk_len(const char* s) { int n = 0; while (s && s[n]) n++; return n; }
static void dk_cpy(char* d, const char* s, int max) { int i = 0; while (s && s[i] && i < max - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static void dk_cat(char* d, const char* s, int max) { int n = dk_len(d); dk_cpy(d + n, s, max - n); }
static int  dk_eq(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int  dk_starts(const char* s, const char* p) { while (*p) { if (*s != *p) return 0; s++; p++; } return 1; }
static char dk_low(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }
static int  dk_ends_ci(const char* s, const char* e) { int a = dk_len(s), b = dk_len(e); if (b > a) return 0; for (int i = 0; i < b; i++) if (dk_low(s[a - b + i]) != dk_low(e[i])) return 0; return 1; }
static int  dk_contains(const char* s, const char* p) { if (!p[0]) return 1; for (int i = 0; s[i]; i++) { int j = 0; while (p[j] && dk_low(s[i + j]) == dk_low(p[j])) j++; if (!p[j]) return 1; } return 0; }
static void dk_itoa(int n, char* o) { IntToString(n, o); }
static void dk_cati(char* d, int n, int max) { char t[16]; dk_itoa(n, t); dk_cat(d, t, max); }

/* ───────────── 색 ───────────── */
static u32 dk_mix(u32 a, u32 b, float t) {
    if (t <= 0) return a; if (t >= 1) return b;
    int it = (int)(t * 256), ia = 256 - it;
    u32 A = ((((a >> 24) & 255) * ia + ((b >> 24) & 255) * it) >> 8);
    u32 R = ((((a >> 16) & 255) * ia + ((b >> 16) & 255) * it) >> 8);
    u32 G = ((((a >> 8) & 255) * ia + ((b >> 8) & 255) * it) >> 8);
    u32 B = (((a & 255) * ia + (b & 255) * it) >> 8);
    return (A << 24) | (R << 16) | (G << 8) | B;
}
static u32 dk_over(u32 base, u32 c) {  /* c(알파) 를 불투명 base 위에 */
    u32 a = c >> 24, ia = 255 - a;
    u32 R = (((c >> 16) & 255) * a + ((base >> 16) & 255) * ia) / 255;
    u32 G = (((c >> 8) & 255) * a + ((base >> 8) & 255) * ia) / 255;
    u32 B = ((c & 255) * a + (base & 255) * ia) / 255;
    return 0xFF000000 | (R << 16) | (G << 8) | B;
}
static u32 dk_alpha(u32 c, int a) { return ((u32)a << 24) | (c & 0xFFFFFF); }
static float dk_luma(u32 c) { return (0.299f * ((c >> 16) & 255) + 0.587f * ((c >> 8) & 255) + 0.114f * (c & 255)) / 255.0f; }

/* ───────────── 픽셀 ───────────── */
static void dk_put(int x, int y, u32 c) {
    if (x < g_cx0 || x >= g_cx1 || y < g_cy0 || y >= g_cy1) return;
    u32 a = c >> 24; if (!a) return;
    u32* p = &back_buffer[(u64)y * fb_stride + x];
    if (a >= 255) { *p = c | 0xFF000000; return; }
    *p = dk_over(*p, c);
}
static void dk_putc(int x, int y, u32 c, float cov) {
    if (cov <= 0) return;
    if (cov < 1) { u32 a = (u32)((c >> 24) * cov); c = (a << 24) | (c & 0xFFFFFF); }
    dk_put(x, y, c);
}

/* ───────────── 도형 (안티앨리어싱) ───────────── */
enum { DK_SOLID = 0, DK_GRAD = 1, DK_GLASS = 2 };
/* mode: SOLID(c1) / GRAD(c1→c2 세로) / GLASS(흐린 배경 위에 c1 색조, c2 의 알파 = 전체 불투명도) */
static void dk_rr_ex(int x, int y, int w, int h, int r, int mode, u32 c1, u32 c2) {
    if (w <= 0 || h <= 0) return;
    if (r * 2 > w) r = w / 2; if (r * 2 > h) r = h / 2;
    int y0 = y < g_cy0 ? g_cy0 : y, y1 = (y + h > g_cy1) ? g_cy1 : y + h;
    int x0 = x < g_cx0 ? g_cx0 : x, x1 = (x + w > g_cx1) ? g_cx1 : x + w;
    if (x0 >= x1 || y0 >= y1) return;
    for (int yy = y0; yy < y1; yy++) {
        float py = yy + 0.5f, dy = 0;
        if (py < y + r) dy = (y + r) - py; else if (py > y + h - r) dy = py - (y + h - r);
        u32 col = c1;
        if (mode == DK_GRAD) col = dk_mix(c1, c2, (float)(yy - y) / (float)(h > 1 ? h - 1 : 1));
        u32* row = &back_buffer[(u64)yy * fb_stride];
        for (int xx = x0; xx < x1; xx++) {
            float cov = 1;
            if (dy > 0) {
                float px = xx + 0.5f, dx = 0;
                if (px < x + r) dx = (x + r) - px; else if (px > x + w - r) dx = px - (x + w - r);
                if (dx > 0) { cov = r - dk_sqrt(dx * dx + dy * dy) + 0.5f; if (cov <= 0) continue; if (cov > 1) cov = 1; }
            }
            u32 cc = col;
            if (mode == DK_GLASS) {
                u32 b = (dk_blur && xx < dk_W && yy < dk_H) ? dk_blur[yy * dk_W + xx] : 0xFF808080;
                cc = (dk_over(b, c1) & 0xFFFFFF) | (c2 & 0xFF000000);
            }
            u32 a = cc >> 24;
            if (cov >= 1 && a >= 255) { row[xx] = cc; continue; }
            dk_putc(xx, yy, cc, cov);
        }
    }
}
static void dk_rr(int x, int y, int w, int h, int r, u32 c) { dk_rr_ex(x, y, w, h, r, DK_SOLID, c, 0); }
static void dk_rrg(int x, int y, int w, int h, int r, u32 a, u32 b) { dk_rr_ex(x, y, w, h, r, DK_GRAD, a, b); }
static void dk_glass(int x, int y, int w, int h, int r, u32 tint) { dk_rr_ex(x, y, w, h, r, DK_GLASS, tint, 0xFF000000); }
static void dk_rect(int x, int y, int w, int h, u32 c) { dk_rr_ex(x, y, w, h, 0, DK_SOLID, c, 0); }
static void dk_rr_border(int x, int y, int w, int h, int r, u32 c) {  /* 1px 테두리 */
    dk_rr(x, y, w, h, r, c);
}

/* 부드러운 그림자 (창 자리 x,y,w,h 는 건너뜀) */
static void dk_shadow(int x, int y, int w, int h, int r, int s, int a0, int oy) {
    int sy = y + oy;
    float hx = w * 0.5f, hy = h * 0.5f, cx = x + hx, cy = sy + hy;
    int yA = sy - s, yB = sy + h + s;
    if (yA < g_cy0) yA = g_cy0; if (yB > g_cy1) yB = g_cy1;
    for (int yy = yA; yy < yB; yy++) {
        int inner = (yy >= y + r && yy < y + h - r);
        for (int xx = x - s; xx < x + w + s; xx++) {
            if (inner && xx >= x + 1 && xx < x + w - 1) { xx = x + w - 2; continue; }
            float qx = dk_abs(xx + 0.5f - cx) - (hx - r), qy = dk_abs(yy + 0.5f - cy) - (hy - r);
            float mx = qx > 0 ? qx : 0, my = qy > 0 ? qy : 0;
            float mm = qx > qy ? qx : qy; if (mm > 0) mm = 0;
            float d = dk_sqrt(mx * mx + my * my) + mm - r;
            float t = d <= 0 ? 1 : 1 - d / s; if (t <= 0) continue;
            dk_put(xx, yy, (u32)(a0 * t * t) << 24);
        }
    }
}

static void dk_circle(float cx, float cy, float r, u32 c) {
    int x0 = (int)(cx - r - 1), x1 = (int)(cx + r + 2), y0 = (int)(cy - r - 1), y1 = (int)(cy + r + 2);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
        dk_putc(x, y, c, dk_cl(r - dk_sqrt(dx * dx + dy * dy) + 0.5f));
    }
}
static void dk_ring(float cx, float cy, float r, float th, u32 c) {
    int x0 = (int)(cx - r - th - 1), x1 = (int)(cx + r + th + 2), y0 = (int)(cy - r - th - 1), y1 = (int)(cy + r + th + 2);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
        float d = dk_abs(dk_sqrt(dx * dx + dy * dy) - r);
        dk_putc(x, y, c, dk_cl(th * 0.5f - d + 0.5f));
    }
}
static void dk_ering(float cx, float cy, float rx, float ry, float th, u32 c) { /* 타원 테두리 */
    int x0 = (int)(cx - rx - th - 1), x1 = (int)(cx + rx + th + 2), y0 = (int)(cy - ry - th - 1), y1 = (int)(cy + ry + th + 2);
    float m = rx < ry ? rx : ry;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
        float d = dk_abs(dk_sqrt(dx * dx + dy * dy) - 1) * m;
        dk_putc(x, y, c, dk_cl(th * 0.5f - d + 0.5f));
    }
}
static void dk_line(float x0, float y0, float x1, float y1, float th, u32 c) {
    float mnx = x0 < x1 ? x0 : x1, mxx = x0 > x1 ? x0 : x1, mny = y0 < y1 ? y0 : y1, mxy = y0 > y1 ? y0 : y1;
    float vx = x1 - x0, vy = y1 - y0, L = vx * vx + vy * vy; if (L < 0.0001f) L = 0.0001f;
    for (int y = (int)(mny - th - 1); y < (int)(mxy + th + 2); y++)
        for (int x = (int)(mnx - th - 1); x < (int)(mxx + th + 2); x++) {
            float px = x + 0.5f - x0, py = y + 0.5f - y0;
            float t = (px * vx + py * vy) / L; if (t < 0) t = 0; if (t > 1) t = 1;
            float dx = px - vx * t, dy = py - vy * t;
            dk_putc(x, y, c, dk_cl(th * 0.5f - dk_sqrt(dx * dx + dy * dy) + 0.5f));
        }
}
/* 볼록 다각형 채우기 */
static void dk_poly(const float* p, int n, u32 c) {
    float mnx = 1e9f, mny = 1e9f, mxx = -1e9f, mxy = -1e9f, area = 0;
    for (int i = 0; i < n; i++) {
        float x = p[i * 2], y = p[i * 2 + 1];
        if (x < mnx) mnx = x; if (x > mxx) mxx = x; if (y < mny) mny = y; if (y > mxy) mxy = y;
        int j = (i + 1) % n; area += p[i * 2] * p[j * 2 + 1] - p[j * 2] * p[i * 2 + 1];
    }
    float sg = area > 0 ? 1.0f : -1.0f;
    for (int y = (int)mny - 1; y < (int)mxy + 2; y++) for (int x = (int)mnx - 1; x < (int)mxx + 2; x++) {
        float md = 1e9f, px = x + 0.5f, py = y + 0.5f;
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n;
            float ex = p[j * 2] - p[i * 2], ey = p[j * 2 + 1] - p[i * 2 + 1];
            float len = dk_sqrt(ex * ex + ey * ey); if (len < 0.001f) continue;
            float d = sg * (ex * (py - p[i * 2 + 1]) - ey * (px - p[i * 2])) / len;
            if (d < md) md = d;
        }
        dk_putc(x, y, c, dk_cl(md + 0.5f));
    }
}

/* ───────────── 글자 ───────────── */
static void dk_text(int x, int y, const char* s, u32 c, int sz) { Alu_DrawString(x, y, s, c, sz); }
static void dk_bold(int x, int y, const char* s, u32 c, int sz) { Alu_DrawString(x, y, s, c, sz); Alu_DrawString(x + 1, y, s, c, sz); }
static int  dk_tw(const char* s, int sz) { return Alu_GetTextWidth(s, sz); }
static void dk_textc(int cx, int y, const char* s, u32 c, int sz) { Alu_DrawString(cx - dk_tw(s, sz) / 2, y, s, c, sz); }
static void dk_textr(int rx, int y, const char* s, u32 c, int sz) { Alu_DrawString(rx - dk_tw(s, sz), y, s, c, sz); }
static void dk_shadow_text(int x, int y, const char* s, u32 c, int sz) {
    Alu_DrawString(x + 1, y + 1, s, 0x90000000, sz); Alu_DrawString(x, y, s, c, sz);
}
/* 너비를 넘으면 … 으로 자르기 */
static void dk_fit(const char* s, int sz, int maxw, char* out, int max) {
    dk_cpy(out, s, max);
    if (dk_tw(out, sz) <= maxw) return;
    int n = dk_len(out);
    while (n > 0) {
        n--; while (n > 0 && (out[n] & 0xC0) == 0x80) n--;
        out[n] = 0;
        char t[160]; dk_cpy(t, out, 150); dk_cat(t, "\xE2\x80\xA6", 160);
        if (dk_tw(t, sz) <= maxw) { dk_cpy(out, t, max); return; }
    }
}
/* 고정폭 글자 (터미널) : ASCII 는 sz*0.6, 그 외는 2칸 */
static int dk_mono(int x, int y, const char* s, u32 c, int sz, int cw) {
    char one[8]; int col = 0;
    while (*s) {
        const char* st = s; u32 cp = DecodeUTF8(&s); if (!cp) break;
        int n = (int)(s - st); for (int i = 0; i < n && i < 7; i++) one[i] = st[i]; one[n < 7 ? n : 7] = 0;
        int cells = cp < 0x1100 ? 1 : 2;
        if (cp != ' ') { int gw = dk_tw(one, sz); Alu_DrawString(x + col * cw + (cells * cw - gw) / 2, y, one, c, sz); }
        col += cells;
    }
    return col;
}
static int dk_mono_cols(const char* s) { int col = 0; while (*s) { u32 cp = DecodeUTF8(&s); if (!cp) break; col += cp < 0x1100 ? 1 : 2; } return col; }

/* ───────────── 배경화면 생성 ───────────── */
typedef struct { u32 sky[4]; int skyY[4]; float sunx, suny, sunr, glow; u32 sunc; u32 lt[6], lb[6]; int stars; } DkPal;
static void dk_pal(int id, DkPal* p) {
    static const u32 S0[4] = { 0xFFEE9E78, 0xFFF0B394, 0xFFF2CBBC, 0xFFE8C9CC };
    static const u32 T0[6] = { 0xFFDCC6D4, 0xFFC4B6D8, 0xFFA99ECD, 0xFF958DC6, 0xFF7E7AB7, 0xFF64619E };
    static const u32 B0[6] = { 0xFFC9B8D5, 0xFFAB9FCB, 0xFF9188C0, 0xFF7C77B4, 0xFF61609C, 0xFF484986 };
    static const u32 S1[4] = { 0xFF070B22, 0xFF141C45, 0xFF2A3466, 0xFF464B83 };
    static const u32 T1[6] = { 0xFF3A4378, 0xFF2F386B, 0xFF262E5E, 0xFF1E2552, 0xFF171D45, 0xFF10153A };
    static const u32 B1[6] = { 0xFF2E3668, 0xFF252D5C, 0xFF1D2550, 0xFF171E46, 0xFF11173B, 0xFF0B0F2E };
    static const u32 S2[4] = { 0xFF7AA6E0, 0xFFA9C6EE, 0xFFE9D3E4, 0xFFF6D9DF };
    static const u32 T2[6] = { 0xFFB7C6E0, 0xFF98AED6, 0xFF7C95C6, 0xFF6680B6, 0xFF506AA2, 0xFF3D5690 };
    static const u32 B2[6] = { 0xFFA2B5D7, 0xFF8299C9, 0xFF6880B6, 0xFF526CA4, 0xFF3E588F, 0xFF2D447B };
    const u32 *s = S0, *t = T0, *b = B0;
    p->skyY[0] = 0; p->skyY[1] = 200; p->skyY[2] = 330; p->skyY[3] = 430;
    p->sunx = 720; p->suny = 330; p->sunr = 380; p->glow = 0.85f; p->sunc = 0xFFFFF8F0; p->stars = 0;
    if (id == 1) { s = S1; t = T1; b = B1; p->sunx = 990; p->suny = 160; p->sunr = 160; p->glow = 0.35f; p->sunc = 0xFFF4F1E6; p->stars = 1; }
    if (id == 2) { s = S2; t = T2; b = B2; p->sunx = 520; p->suny = 400; p->sunr = 300; p->glow = 0.55f; p->sunc = 0xFFFFF4E0; }
    for (int i = 0; i < 4; i++) p->sky[i] = s[i];
    for (int i = 0; i < 6; i++) { p->lt[i] = t[i]; p->lb[i] = b[i]; }
}
static void dk_gen_wall(u32* out, int w, int h, int id) {
    DkPal P; dk_pal(id, &P);
    static const float base[6] = { 395, 445, 505, 565, 640, 725 }, amp[6] = { 22, 34, 30, 36, 40, 34 }, ph[6] = { 0.3f, 2.1f, 4.0f, 1.2f, 5.1f, 3.3f };
    for (int y = 0; y < h; y++) {
        float Y = y * 800.0f / h;
        u32 sky;
        if (Y <= P.skyY[1]) sky = dk_mix(P.sky[0], P.sky[1], Y / P.skyY[1]);
        else if (Y <= P.skyY[2]) sky = dk_mix(P.sky[1], P.sky[2], (Y - P.skyY[1]) / (P.skyY[2] - P.skyY[1]));
        else sky = dk_mix(P.sky[2], P.sky[3], dk_cl((Y - P.skyY[2]) / (P.skyY[3] - P.skyY[2])));
        for (int x = 0; x < w; x++) {
            float X = x * 1280.0f / w;
            int layer = -1; float ridge = 0;
            for (int L = 5; L >= 0; L--) {
                float r = base[L] + amp[L] * (0.55f * dk_sin(X * 0.0042f + ph[L]) + 0.30f * dk_sin(X * 0.0113f + ph[L] * 2) + 0.15f * dk_sin(X * 0.027f + ph[L] * 3));
                if (Y >= r) { layer = L; ridge = r; break; }
            }
            float dx = X - P.sunx, dy = Y - P.suny, d = dk_sqrt(dx * dx + dy * dy);
            float g1 = dk_cl(1 - d / P.sunr); g1 = g1 * g1 * P.glow;
            float g2 = dk_cl(1 - d / (P.sunr * 0.3f)); g2 = g2 * g2;
            float g = dk_cl(g1 + g2);
            u32 c;
            if (layer < 0) {
                c = dk_mix(sky, P.sunc, g);
                if (P.stars) {
                    u32 hh = dk_hash((u32)X, (u32)Y);
                    if ((hh & 1023) < 3 && Y < 380) c = dk_mix(c, 0xFFFFFFFF, 0.4f + (float)((hh >> 10) & 255) / 512.0f);
                }
            } else {
                c = dk_mix(P.lt[layer], P.lb[layer], dk_cl((Y - ridge) / 190.0f));
                if (layer < 2) c = dk_mix(c, P.sunc, g * 0.35f);
                float edge = dk_cl(1 - (Y - ridge)); if (edge > 0) c = dk_mix(c, sky, edge * 0.5f);
            }
            int n = (int)(dk_hash((u32)x, (u32)y) % 3) - 1;   /* 디더링 (띠 무늬 방지) */
            int R = (int)((c >> 16) & 255) + n, G = (int)((c >> 8) & 255) + n, B = (int)(c & 255) + n;
            if (R < 0) R = 0; if (R > 255) R = 255; if (G < 0) G = 0; if (G > 255) G = 255; if (B < 0) B = 0; if (B > 255) B = 255;
            out[y * w + x] = 0xFF000000 | ((u32)R << 16) | ((u32)G << 8) | (u32)B;
        }
    }
}

/* BMP 배경 (\AluOS\wallpaper.bmp) — 화면을 꽉 채우도록 자르고 늘림 */
static int dk_load_bmp_wall(u32* out, int w, int h) {
    u64 cap = 16ULL * 1024 * 1024; u8* buf = (u8*)efi_malloc(cap); if (!buf) return 0;
    buf[0] = 0; Alu_FileRead("\\AluOS\\wallpaper.bmp", (char*)buf, (int)cap);
    int ok = 0;
    if (buf[0] == 'B' && buf[1] == 'M') {
        u32 off = *(u32*)(buf + 10); int bw = *(int*)(buf + 18), bh = *(int*)(buf + 22); int bpp = *(u16*)(buf + 28);
        int topdown = bh < 0; if (bh < 0) bh = -bh;
        if ((bpp == 24 || bpp == 32) && bw > 0 && bh > 0) {
            int stride = ((bw * (bpp / 8)) + 3) & ~3;
            float sc = (float)w / bw; if ((float)h / bh > sc) sc = (float)h / bh;
            float ox = (bw * sc - w) / 2, oy = (bh * sc - h) / 2;
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                int sx = (int)((x + ox) / sc), sy = (int)((y + oy) / sc);
                if (sx >= bw) sx = bw - 1; if (sy >= bh) sy = bh - 1;
                int ry = topdown ? sy : (bh - 1 - sy);
                u8* p = buf + off + (u64)ry * stride + (u64)sx * (bpp / 8);
                out[y * w + x] = 0xFF000000 | ((u32)p[2] << 16) | ((u32)p[1] << 8) | p[0];
            }
            ok = 1;
        }
    }
    efi_free(buf);
    return ok;
}

/* 흐림 (1/8 축소 → 상자 흐림 3회 → 확대) */
static void dk_make_blur(void) {
    int sw = dk_W / 8 + 1, sh = dk_H / 8 + 1;
    static u32 sm[2][400 * 240];
    if (sw > 400 || sh > 240) { sw = 400; sh = 240; }
    for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) {
        u32 R = 0, G = 0, B = 0, n = 0;
        for (int yy = 0; yy < 8; yy++) for (int xx = 0; xx < 8; xx++) {
            int X = x * 8 + xx, Y = y * 8 + yy; if (X >= dk_W) X = dk_W - 1; if (Y >= dk_H) Y = dk_H - 1;
            u32 c = dk_wall[Y * dk_W + X]; R += (c >> 16) & 255; G += (c >> 8) & 255; B += c & 255; n++;
        }
        if (!n) n = 1; sm[0][y * sw + x] = 0xFF000000 | ((R / n) << 16) | ((G / n) << 8) | (B / n);
    }
    for (int pass = 0; pass < 3; pass++) for (int dir = 0; dir < 2; dir++) {
        u32* src = sm[0]; u32* dst = sm[1]; int rad = 3;
        for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) {
            u32 R = 0, G = 0, B = 0, n = 0;
            for (int k = -rad; k <= rad; k++) {
                int X = dir ? x : x + k, Y = dir ? y + k : y;
                if (X < 0) X = 0; if (Y < 0) Y = 0; if (X >= sw) X = sw - 1; if (Y >= sh) Y = sh - 1;
                u32 c = src[Y * sw + X]; R += (c >> 16) & 255; G += (c >> 8) & 255; B += c & 255; n++;
            }
            dst[y * sw + x] = 0xFF000000 | ((R / n) << 16) | ((G / n) << 8) | (B / n);
        }
        for (int i = 0; i < sw * sh; i++) sm[0][i] = sm[1][i];
    }
    for (int y = 0; y < dk_H; y++) {
        float fy = (y + 0.5f) / 8 - 0.5f; int y0 = (int)fy; if (fy < 0) { fy = 0; y0 = 0; } float ty = fy - y0; int y1 = y0 + 1 < sh ? y0 + 1 : y0;
        for (int x = 0; x < dk_W; x++) {
            float fx = (x + 0.5f) / 8 - 0.5f; int x0 = (int)fx; if (fx < 0) { fx = 0; x0 = 0; } float tx = fx - x0; int x1 = x0 + 1 < sw ? x0 + 1 : x0;
            u32 a = dk_mix(sm[0][y0 * sw + x0], sm[0][y0 * sw + x1], tx), b = dk_mix(sm[0][y1 * sw + x0], sm[0][y1 * sw + x1], tx);
            dk_blur[y * dk_W + x] = dk_mix(a, b, ty);
        }
    }
}
static float dk_area_luma(int x, int y, int w, int h) {
    float s = 0; int n = 0;
    for (int yy = y; yy < y + h; yy += 4) for (int xx = x; xx < x + w; xx += 4) {
        if (xx < 0 || yy < 0 || xx >= dk_W || yy >= dk_H) continue; s += dk_luma(dk_blur[yy * dk_W + xx]); n++;
    }
    return n ? s / n : 0.5f;
}
static void dk_set_wallpaper(int id) {
    dk_wall_id = id;
    if (!(id == 3 && dk_load_bmp_wall(dk_wall, dk_W, dk_H))) { if (id == 3) dk_wall_id = 0; dk_gen_wall(dk_wall, dk_W, dk_H, dk_wall_id); }
    dk_make_blur();
    dk_bar_light = dk_area_luma(0, 0, dk_W, 32) > 0.80f;
    dk_wid_light = dk_area_luma(dk_W - 300, 40, 290, 440) > 0.80f;
}
static void dk_blit_wall(void) {
    for (int y = 0; y < dk_H; y++) memcpy(&back_buffer[(u64)y * fb_stride], &dk_wall[y * dk_W], (u64)dk_W * 4);
}
static void dk_blit_blur(int tint) {
    for (int y = 0; y < dk_H; y++) {
        u32* row = &back_buffer[(u64)y * fb_stride]; u32* src = &dk_blur[y * dk_W];
        for (int x = 0; x < dk_W; x++) row[x] = dk_over(src[x], (u32)tint);
    }
}

/* ───────────── 앱 목록 ───────────── */
enum {
    APP_FILES = 0, APP_TERM, APP_DOCS, APP_MEMO, APP_CALC, APP_SETTINGS, APP_TASK, APP_SNAKE,
    APP_BROWSER, APP_3DWORK, APP_3DBLOCK, APP_BLOCKWORLD, APP_PHOTO, APP_SERVER, APP_PYTHON,
    APP_BUILTIN_COUNT
};
#define DK_MAX_APPS (APP_BUILTIN_COUNT + 8)
#define APP_DRAWER  100
typedef void (*DkAppFn)(int x, int y, int w, int h);
static const char* dk_app_name[DK_MAX_APPS] = {
    "파일", "터미널", "문서", "메모", "계산기", "설정", "작업 관리자", "뱀 게임",
    "Cracker Browser", "3D 공방", "3D 블록", "블록 월드", "사진", "옥토버스 서버", "파이썬"
};
static u32 dk_app_color[DK_MAX_APPS];
static DkAppFn dk_app_fn[DK_MAX_APPS];
static int dk_app_count = APP_BUILTIN_COUNT;
/* 기본 창 크기 */
static const short dk_app_wh[APP_BUILTIN_COUNT][2] = {
    {820, 552}, {820, 534}, {700, 520}, {420, 420}, {340, 470}, {760, 520}, {600, 440}, {492, 432},
    {900, 580}, {560, 360}, {560, 360}, {560, 360}, {560, 360}, {560, 360}, {560, 360}
};
/* 앱 서랍 순서 (가나다) */
static int dk_drawer_order[DK_MAX_APPS] = {
    APP_3DWORK, APP_3DBLOCK, APP_BROWSER, APP_CALC, APP_MEMO, APP_DOCS, APP_SNAKE, APP_BLOCKWORLD,
    APP_PHOTO, APP_SETTINGS, APP_SERVER, APP_TASK, APP_TERM, APP_PYTHON, APP_FILES
};

/* ───────────── 아이콘 ───────────── */
static void dk_folder_shape(float x, float y, float u) {
    dk_rr((int)(x + 12 * u), (int)(y + 15 * u), (int)(20 * u), (int)(10 * u), (int)(3 * u), 0xFF2F74E6);
    dk_rr((int)(x + 12 * u), (int)(y + 19 * u), (int)(40 * u), (int)(30 * u), (int)(4 * u), 0xFF3B82F6);
    dk_rrg((int)(x + 12 * u), (int)(y + 25 * u), (int)(40 * u), (int)(25 * u), (int)(4 * u), 0xFF73ADFF, 0xFF4A90F7);
}
static void dk_icon(int id, int x, int y, int s) {
    float u = s / 64.0f;
    int R = (int)(s * 0.23f);
#define IX(v) (x + (v) * u)
#define IY(v) (y + (v) * u)
    switch (id) {
    case APP_DRAWER:
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) dk_circle(IX(20 + j * 12), IY(20 + i * 12), 3.4f * u, 0xFF2B2B2B);
        break;
    case APP_FILES:
        dk_rrg(x, y, s, s, R, 0xFFF7FAFF, 0xFFDCE6F6);
        dk_folder_shape((float)x, (float)y, u);
        break;
    case APP_DOCS:
        dk_rrg(x, y, s, s, R, 0xFFF7FAFF, 0xFFDCE6F6);
        dk_rrg((int)IX(18), (int)IY(10), (int)(28 * u), (int)(44 * u), (int)(4 * u), 0xFF3D8BFD, 0xFF1F6FEB);
        for (int i = 0; i < 4; i++) dk_line(IX(23), IY(24 + i * 7), IX(i == 3 ? 34 : 41), IY(24 + i * 7), 2.4f * u, 0xFFFFFFFF);
        break;
    case APP_TERM:
        dk_rrg(x, y, s, s, R, 0xFF3A3F47, 0xFF1C2026);
        dk_circle(IX(14), IY(13), 2.2f * u, 0xFFFF5F57); dk_circle(IX(21), IY(13), 2.2f * u, 0xFFFEBC2E); dk_circle(IX(28), IY(13), 2.2f * u, 0xFF28C840);
        dk_line(IX(17), IY(30), IX(25), IY(37), 3.2f * u, 0xFF4ADE80); dk_line(IX(25), IY(37), IX(17), IY(44), 3.2f * u, 0xFF4ADE80);
        dk_line(IX(29), IY(45), IX(44), IY(45), 3.2f * u, 0xFFFFFFFF);
        break;
    case APP_MEMO:
        dk_rrg(x, y, s, s, R, 0xFFFFF4B8, 0xFFFAD250);
        dk_rect((int)IX(8), (int)IY(12), (int)(48 * u), (int)(3 * u), 0xFFF59E0B);
        for (int i = 0; i < 3; i++) dk_line(IX(14), IY(26 + i * 8), IX(i == 2 ? 34 : 48), IY(26 + i * 8), 1.6f * u, 0xFFB08214);
        dk_line(IX(38), IY(50), IX(52), IY(36), 2.6f * u, 0xFF5B4B2A);
        break;
    case APP_CALC:
        dk_rrg(x, y, s, s, R, 0xFF555B64, 0xFF2E3238);
        dk_rr((int)IX(12), (int)IY(10), (int)(40 * u), (int)(14 * u), (int)(3 * u), 0xFFCDEFD0);
        {
            u32 bc[4] = { 0xFFE5E7EB, 0xFFE5E7EB, 0xFFE5E7EB, 0xFFF59E0B };
            for (int i = 0; i < 4; i++) dk_rr((int)IX(12 + (i % 2) * 22), (int)IY(30 + (i / 2) * 14), (int)(18 * u), (int)(11 * u), (int)(3 * u), bc[i]);
            dk_line(IX(17), IY(35.5f), IX(25), IY(35.5f), 1.4f * u, 0xFF333333); dk_line(IX(21), IY(32), IX(21), IY(39), 1.4f * u, 0xFF333333);
            dk_line(IX(40), IY(33), IX(46), IY(39), 1.4f * u, 0xFF333333); dk_line(IX(46), IY(33), IX(40), IY(39), 1.4f * u, 0xFF333333);
            dk_line(IX(17), IY(48), IX(25), IY(48), 1.4f * u, 0xFF333333);
            dk_line(IX(39), IY(47.5f), IX(47), IY(47.5f), 1.4f * u, 0xFFFFFFFF); dk_line(IX(39), IY(50.5f), IX(47), IY(50.5f), 1.4f * u, 0xFFFFFFFF);
        }
        break;
    case APP_SETTINGS:
        dk_rrg(x, y, s, s, R, 0xFF8E949C, 0xFF5A5F67);
        for (int k = 0; k < 8; k++) {
            float a = k * 0.785398f;
            dk_line(IX(32 + dk_cos(a) * 11), IY(32 + dk_sin(a) * 11), IX(32 + dk_cos(a) * 18), IY(32 + dk_sin(a) * 18), 7.5f * u, 0xFFFFFFFF);
        }
        dk_circle(IX(32), IY(32), 14.5f * u, 0xFFFFFFFF);
        dk_circle(IX(32), IY(32), 6.5f * u, 0xFF71777F);
        break;
    case APP_TASK:
        dk_rrg(x, y, s, s, R, 0xFF2BB463, 0xFF157A3F);
        {
            float pts[] = { 9, 34, 21, 34, 26, 22, 33, 45, 39, 29, 43, 34, 55, 34 };
            for (int i = 0; i < 6; i++) dk_line(IX(pts[i * 2]), IY(pts[i * 2 + 1]), IX(pts[i * 2 + 2]), IY(pts[i * 2 + 3]), 3.2f * u, 0xFFFFFFFF);
        }
        break;
    case APP_SNAKE:
        dk_rrg(x, y, s, s, R, 0xFF34403F, 0xFF1D2525);
        {
            int sq[][2] = { {14, 38}, {23, 38}, {32, 38}, {32, 29}, {41, 29} };
            for (int i = 0; i < 5; i++) dk_rr((int)IX(sq[i][0]), (int)IY(sq[i][1]), (int)(8 * u), (int)(8 * u), (int)(1.5f * u), i == 4 ? 0xFF4ADE80 : 0xFF22A35A);
            dk_circle(IX(46), IY(46), 3.6f * u, 0xFFEF4444);
        }
        break;
    case APP_BROWSER:
        dk_rrg(x, y, s, s, R, 0xFF5C97FA, 0xFF1D5BD6);
        dk_ring(IX(31), IY(34), 15 * u, 2.6f * u, 0xFFFFFFFF);
        dk_ering(IX(31), IY(34), 6.5f * u, 15 * u, 2.2f * u, 0xFFFFFFFF);
        dk_line(IX(16), IY(34), IX(46), IY(34), 2.2f * u, 0xFFFFFFFF);
        dk_line(IX(19), IY(26), IX(43), IY(26), 2.0f * u, 0xFFFFFFFF);
        dk_line(IX(19), IY(42), IX(43), IY(42), 2.0f * u, 0xFFFFFFFF);
        dk_circle(IX(48), IY(16), 7.5f * u, 0xFFFFFFFF); dk_circle(IX(48), IY(16), 5.5f * u, 0xFFF59E0B);
        break;
    case APP_3DWORK:
        dk_rrg(x, y, s, s, R, 0xFFFF9447, 0xFFE8590C);
        dk_rr((int)IX(26), (int)IY(25), (int)(14 * u), (int)(14 * u), (int)(1 * u), 0xFFFFD9BF);
        dk_line(IX(19), IY(12), IX(19), IY(46), 2.6f * u, 0xFFFFFFFF); dk_line(IX(19), IY(46), IX(52), IY(46), 2.6f * u, 0xFFFFFFFF);
        dk_line(IX(19), IY(46), IX(10), IY(55), 2.6f * u, 0xFFFFFFFF);
        break;
    case APP_3DBLOCK:
        dk_rrg(x, y, s, s, R, 0xFF9B6CF7, 0xFF5B21B6);
        {
            float a[8][2] = { {16, 26}, {40, 26}, {40, 50}, {16, 50}, {25, 16}, {49, 16}, {49, 40}, {25, 40} };
            int e[12][2] = { {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7} };
            for (int i = 0; i < 12; i++) dk_line(IX(a[e[i][0]][0]), IY(a[e[i][0]][1]), IX(a[e[i][1]][0]), IY(a[e[i][1]][1]), 1.8f * u, 0xFFFFFFFF);
        }
        break;
    case APP_BLOCKWORLD:
        dk_rrg(x, y, s, s, R, 0xFF94D6FF, 0xFF4AAEEB);
        {
            float top[] = { IX(32), IY(13), IX(51), IY(23), IX(32), IY(33), IX(13), IY(23) };
            float lf[] = { IX(13), IY(23), IX(32), IY(33), IX(32), IY(54), IX(13), IY(44) };
            float rt[] = { IX(32), IY(33), IX(51), IY(23), IX(51), IY(44), IX(32), IY(54) };
            float lg[] = { IX(13), IY(23), IX(32), IY(33), IX(32), IY(38), IX(13), IY(28) };
            float rg[] = { IX(32), IY(33), IX(51), IY(23), IX(51), IY(28), IX(32), IY(38) };
            dk_poly(lf, 4, 0xFF9A6B3F); dk_poly(rt, 4, 0xFF7A5230); dk_poly(top, 4, 0xFF72CF4C);
            dk_poly(lg, 4, 0xFF5DB33D); dk_poly(rg, 4, 0xFF4E9A34);
        }
        break;
    case APP_PHOTO:
        dk_rrg(x, y, s, s, R, 0xFFFFFFFF, 0xFFEEF2F7);
        dk_rr((int)IX(11), (int)IY(13), (int)(42 * u), (int)(38 * u), (int)(4 * u), 0xFF9FD6FF);
        Alu_PushClip((int)IX(11), (int)IY(13), (int)(42 * u), (int)(38 * u));
        dk_circle(IX(42), IY(23), 4.5f * u, 0xFFFFD43B);
        { float m1[] = { IX(8), IY(52), IX(26), IY(28), IX(44), IY(52) }; dk_poly(m1, 3, 0xFF34A853); }
        { float m2[] = { IX(28), IY(52), IX(42), IY(35), IX(58), IY(52) }; dk_poly(m2, 3, 0xFF23864A); }
        Alu_PopClip();
        break;
    case APP_SERVER:
        dk_rrg(x, y, s, s, R, 0xFF9466F7, 0xFF6427D9);
        for (int i = 0; i < 2; i++) {
            dk_rr((int)IX(13), (int)IY(16 + i * 17), (int)(38 * u), (int)(12 * u), (int)(4 * u), 0xFFEDE7FF);
            dk_circle(IX(20), IY(22 + i * 17), 2.3f * u, i ? 0xFFEF4444 : 0xFF22C55E);
            dk_line(IX(28), IY(22 + i * 17), IX(44), IY(22 + i * 17), 1.8f * u, 0xFFA78BFA);
        }
        dk_circle(IX(32), IY(56), 9 * u, 0x40FFFFFF);
        break;
    case APP_PYTHON:
        dk_rrg(x, y, s, s, R, 0xFFFAFBFD, 0xFFE2E8F0);
        dk_rr((int)IX(15), (int)IY(13), (int)(24 * u), (int)(22 * u), (int)(7 * u), 0xFF3776AB);
        dk_rr((int)IX(25), (int)IY(29), (int)(24 * u), (int)(22 * u), (int)(7 * u), 0xFFFFD43B);
        dk_circle(IX(21), IY(18), 2 * u, 0xFFFFFFFF); dk_circle(IX(43), IY(46), 2 * u, 0xFFFFFFFF);
        break;
    default:
        if (id >= APP_BUILTIN_COUNT && id < dk_app_count) {
            u32 c = dk_app_color[id];
            dk_rrg(x, y, s, s, R, dk_mix(c, 0xFFFFFFFF, 0.18f), dk_mix(c, 0xFF000000, 0.15f));
            char one[8] = { 0 }; const char* p = dk_app_name[id]; const char* q = p; DecodeUTF8(&q);
            for (int i = 0; i < (int)(q - p) && i < 7; i++) one[i] = p[i];
            int sz = (int)(28 * u); dk_textc(x + s / 2, y + (s - sz) / 2 - (int)(2 * u), one, 0xFFFFFFFF, sz);
        }
        break;
    }
#undef IX
#undef IY
}

/* 바탕화면 아이콘 (드라이브 / 폴더 / HTML / EXPY / 일반 파일) */
enum { DKI_DRIVE, DKI_FOLDER, DKI_HTML, DKI_EXPY, DKI_FILE };
static void dk_file_icon(int kind, int x, int y, int s) {
    float u = s / 48.0f;
#define FX(v) (x + (v) * u)
#define FY(v) (y + (v) * u)
    if (kind == DKI_DRIVE) {
        dk_shadow((int)FX(4), (int)FY(14), (int)(40 * u), (int)(20 * u), (int)(5 * u), 4, 40, 2);
        dk_rrg((int)FX(4), (int)FY(14), (int)(40 * u), (int)(20 * u), (int)(5 * u), 0xFFFFFFFF, 0xFFE3E6EA);
        dk_line(FX(8), FY(27), FX(40), FY(27), 1, 0x30000000);
        dk_circle(FX(37), FY(22), 2.2f * u, 0xFF22C55E);
    } else if (kind == DKI_FOLDER) {
        dk_folder_shape(x - 8 * u, y - 6 * u, u * 1.0f);
    } else {
        float pg[] = { FX(10), FY(3), FX(30), FY(3), FX(38), FY(11), FX(38), FY(44), FX(10), FY(44) };
        dk_poly(pg, 5, 0xFFFFFFFF);
        float fold[] = { FX(30), FY(3), FX(38), FY(11), FX(30), FY(11) };
        dk_poly(fold, 3, 0xFFD1D5DB);
        u32 lc = kind == DKI_HTML ? 0xFF2F74E6 : (kind == DKI_EXPY ? 0xFF7C3AED : 0xFF9CA3AF);
        for (int i = 0; i < 3; i++) dk_line(FX(15), FY(15 + i * 5), FX(i == 2 ? 26 : 33), FY(15 + i * 5), 1.5f * u, lc);
        if (kind != DKI_FILE) {
            dk_rr((int)FX(7), (int)FY(30), (int)(34 * u), (int)(11 * u), (int)(2 * u), lc);
            dk_textc((int)FX(24), (int)FY(30.5f), kind == DKI_HTML ? "HTML" : "EXPY", 0xFFFFFFFF, (int)(9 * u));
        }
    }
#undef FX
#undef FY
}

/* ───────────── 입력 도우미 ───────────── */
static int dk_mx = 0, dk_my = 0, dk_click = 0, dk_down = 0, dk_rclick = 0, dk_wheel = 0;
static int dk_inp = 0;          /* 지금 그리는 층이 마우스를 받는지 */
static int dk_kfocus = -1;      /* 키보드를 받는 앱 */
static int dk_in(int x, int y, int w, int h) { return dk_mx >= x && dk_mx < x + w && dk_my >= y && dk_my < y + h; }
static int dk_hov(int x, int y, int w, int h) { return dk_inp && dk_in(x, y, w, h); }
static int dk_clk(int x, int y, int w, int h) { return dk_click && dk_hov(x, y, w, h); }
static int dk_rclk(int x, int y, int w, int h) { return dk_rclick && dk_hov(x, y, w, h); }
static u64 dk_last_t = 0; static int dk_last_tag = -99999;
static int dk_dbl(int tag) {
    int r = (tag == dk_last_tag && dk_now - dk_last_t < 450);
    dk_last_t = dk_now; dk_last_tag = r ? -99999 : tag; return r;
}
static int dk_key_esc(void) { return AluKeyboardScanCode == DK_SCAN_ESC; }

/* ───────────── 알림 (토스트) ───────────── */
static char dk_toast_msg[128]; static u64 dk_toast_t = 0;
static void dk_toast(const char* m) { dk_cpy(dk_toast_msg, m, 128); dk_toast_t = dk_now + 2200; }

/* ───────────── 오른쪽 단추 메뉴 ───────────── */
typedef struct { int open, x, y, n, owner; char item[12][48]; int id[12]; } DkMenu;
static DkMenu dk_menu;
static int dk_menu_owner = -1, dk_menu_pick = -1;    /* 고른 결과 (한 프레임) */
static void dk_menu_begin(int owner, int x, int y) { dk_menu.open = 1; dk_menu.owner = owner; dk_menu.x = x; dk_menu.y = y; dk_menu.n = 0; }
static void dk_menu_add(const char* label, int id) { if (dk_menu.n < 12) { dk_cpy(dk_menu.item[dk_menu.n], label, 48); dk_menu.id[dk_menu.n] = id; dk_menu.n++; } }
static int dk_menu_w(void) { int w = 180; for (int i = 0; i < dk_menu.n; i++) { int t = dk_tw(dk_menu.item[i], 14) + 44; if (t > w) w = t; } return w; }
static int dk_menu_h(void) { int h = 12; for (int i = 0; i < dk_menu.n; i++) h += dk_menu.id[i] < 0 ? 9 : 32; return h; }
static void dk_menu_fix(void) {
    int w = dk_menu_w(), h = dk_menu_h();
    if (dk_menu.x + w > dk_W - 6) dk_menu.x = dk_W - 6 - w;
    if (dk_menu.y + h > dk_H - 6) dk_menu.y = dk_H - 6 - h;
}
static int dk_got(int owner, int id) { return dk_menu_owner == owner && dk_menu_pick == id; }

/* ───────────── 단추 ───────────── */
static int dk_button(int x, int y, int w, int h, const char* label, int style) {
    int hv = dk_hov(x, y, w, h);
    u32 bg = style == 0 ? dk_accent : 0xFFEEF0F3, fg = style == 0 ? 0xFFFFFFFF : 0xFF2B2F36;
    if (style == 2) { bg = 0xFFEF4444; fg = 0xFFFFFFFF; }
    if (hv) bg = style == 1 ? 0xFFE2E5EA : dk_mix(bg, 0xFF000000, 0.1f);
    dk_rr(x, y, w, h, 8, bg);
    dk_textc(x + w / 2, y + (h - 14) / 2 - 1, label, fg, 14);
    return dk_clk(x, y, w, h);
}

/* ───────────── 창 관리자 ───────────── */
typedef struct { int used, x, y, w, h, max, min; } DkWin;
static DkWin dk_win[DK_MAX_APPS];
static int dk_z[DK_MAX_APPS], dk_zn = 0;
static int dk_drag = -1, dk_drag_mode = 0, dk_drag_ox = 0, dk_drag_oy = 0;
static int dk_cascade = 0;
#define DK_TITLE_H 38
#define DK_BAR_H 32

static void dk_zremove(int app) { int k = 0; for (int i = 0; i < dk_zn; i++) if (dk_z[i] != app) dk_z[k++] = dk_z[i]; dk_zn = k; }
static void dk_focus(int app) { dk_zremove(app); dk_z[dk_zn++] = app; dk_win[app].min = 0; }
static int  dk_top(void) { for (int i = dk_zn - 1; i >= 0; i--) if (!dk_win[dk_z[i]].min) return dk_z[i]; return -1; }
static void dk_app_opened(int app);
static void dk_app_closed(int app);
static void dk_open(int app) {
    if (app < 0 || app >= dk_app_count) return;
    DkWin* w = &dk_win[app];
    if (!w->used) {
        int ww = app < APP_BUILTIN_COUNT ? dk_app_wh[app][0] : 600, hh = app < APP_BUILTIN_COUNT ? dk_app_wh[app][1] : 420;
        if (ww > dk_W - 40) ww = dk_W - 40; if (hh > dk_H - 140) hh = dk_H - 140;
        w->w = ww; w->h = hh;
        w->x = (dk_W - 300 - ww) / 2 + 60 + dk_cascade * 28; w->y = 70 + dk_cascade * 24;
        if (w->x < 20) w->x = 20; if (w->x + ww > dk_W) w->x = dk_W - ww;
        dk_cascade = (dk_cascade + 1) % 5;
        w->used = 1; w->max = 0;
        dk_app_opened(app);
    }
    dk_focus(app);
}
static void dk_close(int app) { if (!dk_win[app].used) return; dk_win[app].used = 0; dk_zremove(app); dk_app_closed(app); }
static void dk_minimize(int app) { dk_win[app].min = 1; }
static void dk_wrect(int app, int* x, int* y, int* w, int* h) {
    DkWin* d = &dk_win[app];
    if (d->max) { *x = 0; *y = DK_BAR_H; *w = dk_W; *h = dk_H - DK_BAR_H; }
    else { *x = d->x; *y = d->y; *w = d->w; *h = d->h; }
}
/* 창 본문 배경 (아래 모서리 둥글게) */
static void dk_body(int x, int y, int w, int h, u32 c, int maxed) {
    if (maxed) { dk_rect(x, y, w, h, c); return; }
    dk_rr(x, y, w, h, 10, c); dk_rect(x, y, w, 12 < h ? 12 : h, c);
}

/* ───────────── 앱 상태 ───────────── */
/* 파일 */
static char fm_path[200] = "\\AluOS\\Home";
static char fm_names[32][64]; static int fm_isdir[32], fm_n = 0, fm_sel = -1, fm_grid = 0, fm_dirty = 1, fm_scroll = 0;
static char fm_back[8][200]; static int fm_bn = 0;
/* 문서 */
static char doc_path[200] = ""; static char doc_buf[16384]; static int doc_dirty = 0;
/* 메모 */
static char dk_memo[1024] = ""; static int memo_dirty = 0; static u64 memo_t = 0;
/* 사진 */
static char photo_path[200] = "";
/* 계산기 */
static double calc_acc = 0; static char calc_cur[32] = "0"; static int calc_op = 0, calc_new = 1; static char calc_hist[64] = "";
/* 설정 */
static int set_page = 0;
static u32* dk_thumb[4]; static int dk_thumb_ok[4];
#define DK_TW 176
#define DK_TH 110
/* 뱀 */
static int sn_x[400], sn_y[400], sn_len = 0, sn_dir = 0, sn_ndir = 0, sn_fx = 0, sn_fy = 0, sn_score = 0, sn_best = 0, sn_over = 0; static u64 sn_t = 0;
/* 터미널 */
#define TL_MAX 260
static char tl[TL_MAX][200]; static int tl_n = 0, tl_scroll = 0, tl_cols = 80;
static char tin[200] = ""; static char tcwd[200] = "\\AluOS\\Home";
static char thist[16][200]; static int thn = 0, thpos = -1;

/* ───────────── 공용: 경로 ───────────── */
static void dk_join(char* out, const char* dir, const char* name) {
    dk_cpy(out, dir, 200);
    if (!(dir[0] == '\\' && dir[1] == 0)) dk_cat(out, "\\", 200);
    dk_cat(out, name, 200);
}
static void dk_parent(char* p) {
    int n = dk_len(p); while (n > 1 && p[n - 1] != '\\') n--;
    if (n <= 1) { p[0] = '\\'; p[1] = 0; } else p[n - 1] = 0;
}
static const char* dk_kind(const char* name, int isdir) {
    if (isdir) return "폴더";
    if (dk_ends_ci(name, ".txt")) return "텍스트 문서";
    if (dk_ends_ci(name, ".bat")) return "배치 파일";
    if (dk_ends_ci(name, ".html") || dk_ends_ci(name, ".htm")) return "HTML 문서";
    if (dk_ends_ci(name, ".expy")) return "AluPy 앱";
    if (dk_ends_ci(name, ".efi")) return "EFI 프로그램";
    if (dk_ends_ci(name, ".bmp")) return "BMP 그림";
    if (dk_ends_ci(name, ".ttf")) return "글꼴";
    if (dk_ends_ci(name, ".c") || dk_ends_ci(name, ".h") || dk_ends_ci(name, ".py")) return "소스 코드";
    return "파일";
}
static int dk_is_text(const char* n) {
    return dk_ends_ci(n, ".txt") || dk_ends_ci(n, ".bat") || dk_ends_ci(n, ".html") || dk_ends_ci(n, ".htm") || dk_ends_ci(n, ".md") ||
           dk_ends_ci(n, ".c") || dk_ends_ci(n, ".h") || dk_ends_ci(n, ".py") || dk_ends_ci(n, ".json") || dk_ends_ci(n, ".nsh");
}
static void doc_open(const char* path) {
    dk_cpy(doc_path, path, 200); doc_buf[0] = 0; Alu_FileRead(path, doc_buf, sizeof(doc_buf)); doc_dirty = 0; dk_open(APP_DOCS);
}
/* 파일 열기 (확장자별) */
static void dk_open_file(const char* path) {
    if (Alu_IsDir(path)) { dk_cpy(fm_path, path, 200); fm_dirty = 1; dk_open(APP_FILES); return; }
#ifdef ALUHTML_H
    if (dk_ends_ci(path, ".html") || dk_ends_ci(path, ".htm")) { void br_go_ext(const char*); br_go_ext(path); return; }
#endif
    if (dk_is_text(path)) { doc_open(path); return; }
    if (dk_ends_ci(path, ".bmp")) { dk_cpy(photo_path, path, 200); dk_open(APP_PHOTO); return; }
    if (dk_ends_ci(path, ".expy")) { dk_open(APP_BLOCKWORLD); return; }
    dk_toast("이 파일을 열 수 있는 앱이 없습니다");
}

/* ───────────── 시간 ───────────── */
static const char* dk_wday_k[7] = { "일", "월", "화", "수", "목", "금", "토" };
static int dk_wday(int y, int m, int d) { static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }; if (m < 3) y -= 1; return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7; }
static int dk_mdays(int y, int m) { static const int d[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 }; if (m == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0)) return 29; return d[(m - 1) % 12]; }
static int dk_Y = 2026, dk_M = 1, dk_D = 1, dk_h = 0, dk_m = 0, dk_s = 0;
static void dk_ampm(char* o, int withsec) {  /* "오후 1:26" */
    o[0] = 0; dk_cat(o, dk_h < 12 ? "오전 " : "오후 ", 32);
    int h = dk_h % 12; if (!h) h = 12; dk_cati(o, h, 32); dk_cat(o, ":", 32); if (dk_m < 10) dk_cat(o, "0", 32); dk_cati(o, dk_m, 32);
    if (withsec) { dk_cat(o, ":", 32); if (dk_s < 10) dk_cat(o, "0", 32); dk_cati(o, dk_s, 32); }
}

/* ============================ 파일 ============================ */
static void fm_refresh(void) {
    fm_n = 0; Alu_GetFileList(fm_path, fm_names, fm_isdir, &fm_n);
    for (int i = 0; i < fm_n; i++) for (int j = i + 1; j < fm_n; j++) {   /* 폴더 먼저, 이름순 */
        int sw = 0;
        if (fm_isdir[j] && !fm_isdir[i]) sw = 1;
        else if (fm_isdir[j] == fm_isdir[i]) { int k = 0; while (fm_names[i][k] && dk_low(fm_names[i][k]) == dk_low(fm_names[j][k])) k++; if (dk_low(fm_names[j][k]) < dk_low(fm_names[i][k])) sw = 1; }
        if (sw) { char t[64]; dk_cpy(t, fm_names[i], 64); dk_cpy(fm_names[i], fm_names[j], 64); dk_cpy(fm_names[j], t, 64); int d = fm_isdir[i]; fm_isdir[i] = fm_isdir[j]; fm_isdir[j] = d; }
    }
    fm_sel = -1; fm_scroll = 0; fm_dirty = 0;
}
static void fm_go(const char* p) {
    if (fm_bn < 8) dk_cpy(fm_back[fm_bn++], fm_path, 200);
    else { for (int i = 1; i < 8; i++) dk_cpy(fm_back[i - 1], fm_back[i], 200); dk_cpy(fm_back[7], fm_path, 200); }
    dk_cpy(fm_path, p, 200); fm_dirty = 1;
}
static void fm_new_name(char* out, const char* base, const char* ext) {
    for (int i = 1; i < 100; i++) {
        char nm[64]; dk_cpy(nm, base, 64); if (i > 1) dk_cati(nm, i, 64); dk_cat(nm, ext, 64);
        int found = 0; for (int k = 0; k < fm_n; k++) if (dk_eq(fm_names[k], nm)) found = 1;
        if (!found) { dk_join(out, fm_path, nm); return; }
    }
    dk_join(out, fm_path, base);
}
static void fm_crumbs(int x, int y) {
    const char* root; const char* rest;
    if (dk_starts(fm_path, "\\AluOS\\Home")) { root = "내 파일"; rest = fm_path + 11; }
    else if (dk_starts(fm_path, "\\EFI")) { root = "AluOS 시스템"; rest = fm_path + 4; }
    else { root = "전체 (/)"; rest = fm_path; }
    char last[64]; const char* parts[16]; int pn = 0; char tmp[200]; dk_cpy(tmp, rest, 200);
    for (int i = 0; tmp[i]; i++) if (tmp[i] == '\\') tmp[i] = 0;
    for (int i = 0, n = dk_len(rest); i < n; i++) if (tmp[i] && (i == 0 || tmp[i - 1] == 0) && pn < 16) parts[pn++] = &tmp[i];
    int cx = x;
    dk_text(cx, y, "AluOS", 0xFF6B7280, 15); cx += dk_tw("AluOS", 15) + 8;
    const char* seq[17]; int sn = 0; seq[sn++] = root; for (int i = 0; i < pn; i++) seq[sn++] = parts[i];
    for (int i = 0; i < sn; i++) {
        dk_line((float)cx, (float)y + 4, (float)cx + 4, (float)y + 9, 1.4f, 0xFF9CA3AF); dk_line((float)cx + 4, (float)y + 9, (float)cx, (float)y + 14, 1.4f, 0xFF9CA3AF);
        cx += 12; dk_fit(seq[i], 15, 160, last, 64);
        if (i == sn - 1) dk_bold(cx, y, last, 0xFF111827, 15); else dk_text(cx, y, last, 0xFF6B7280, 15);
        cx += dk_tw(last, 15) + 10;
    }
}
static void app_files(int x, int y, int w, int h, int maxed, int key) {
    (void)key;
    if (fm_dirty) fm_refresh();
    int sb = 196;
    dk_body(x, y, sb, h, 0xFFF4F5F7, maxed); dk_rect(x + sb - 10, y, 10, h, 0xFFF4F5F7);
    dk_rect(x + sb, y, 1, h, 0xFFE5E7EB);
    dk_bold(x + 20, y + 16, "파일", 0xFF111827, 21);
    const char* sl[3] = { "내 파일", "AluOS 시스템", "전체 (/)" };
    const char* sp[3] = { "\\AluOS\\Home", "\\EFI", "\\" };
    int cur = dk_starts(fm_path, "\\AluOS\\Home") ? 0 : (dk_starts(fm_path, "\\EFI") ? 1 : 2);
    for (int i = 0; i < 3; i++) {
        int iy = y + 56 + i * 38, hv = dk_hov(x + 8, iy, sb - 16, 32);
        if (i == cur) dk_rr(x + 8, iy, sb - 16, 32, 9, dk_mix(dk_accent, 0xFFFFFFFF, 0.82f));
        else if (hv) dk_rr(x + 8, iy, sb - 16, 32, 9, 0xFFE9EBEF);
        if (i == 0) { dk_rr(x + 22, iy + 10, 20, 14, 3, dk_accent); dk_rr(x + 22, iy + 8, 9, 5, 2, dk_accent); }
        else { dk_rr(x + 21, iy + 11, 22, 11, 3, 0xFFFFFFFF); dk_rr(x + 21, iy + 11, 22, 11, 3, 0x22000000); dk_circle(x + 38, iy + 16.5f, 1.4f, 0xFF22C55E); }
        if (i == cur) dk_bold(x + 52, iy + 8, sl[i], dk_mix(dk_accent, 0xFF000000, 0.25f), 14); else dk_text(x + 52, iy + 8, sl[i], 0xFF374151, 14);
        if (dk_clk(x + 8, iy, sb - 16, 32)) fm_go(sp[i]);
    }
    dk_text(x + 20, y + h - 26, "오른쪽 단추: 더 보기", 0xFF9CA3AF, 12);

    int mx = x + sb + 1, mw = w - sb - 1;
    /* 도구 막대 */
    int bx = mx + 16, by = y + 12;
    if (dk_hov(bx - 6, by - 4, 30, 30)) dk_rr(bx - 6, by - 4, 30, 30, 8, 0xFFEFF1F4);
    dk_line((float)bx + 12, (float)by + 4, (float)bx + 5, (float)by + 11, 1.8f, 0xFF374151); dk_line((float)bx + 5, (float)by + 11, (float)bx + 12, (float)by + 18, 1.8f, 0xFF374151);
    if (dk_clk(bx - 6, by - 4, 30, 30)) {
        if (fm_bn > 0) { dk_cpy(fm_path, fm_back[--fm_bn], 200); fm_dirty = 1; }
        else if (!(fm_path[0] == '\\' && fm_path[1] == 0)) { char p[200]; dk_cpy(p, fm_path, 200); dk_parent(p); dk_cpy(fm_path, p, 200); fm_dirty = 1; }
    }
    fm_crumbs(mx + 50, y + 15);
    int gx = mx + mw - 42, gy = y + 12;
    if (dk_hov(gx - 4, gy - 4, 30, 30)) dk_rr(gx - 4, gy - 4, 30, 30, 8, 0xFFEFF1F4);
    if (fm_grid) { for (int i = 0; i < 3; i++) dk_rr(gx + 1, gy + 3 + i * 6, 20, 4, 1, 0xFF374151); }
    else { for (int i = 0; i < 4; i++) dk_rr(gx + 1 + (i % 2) * 11, gy + 2 + (i / 2) * 11, 9, 9, 2, 0xFF374151); }
    if (dk_clk(gx - 4, gy - 4, 30, 30)) fm_grid = !fm_grid;

    int ly = y + 54, lh = h - 54;
    if (dk_inp && dk_in(mx, ly, mw, lh) && AluMouseScroll) { fm_scroll -= AluMouseScroll * 40; }
    if (fm_scroll < 0) fm_scroll = 0;
    int clicked_item = -2;
    if (!fm_grid) {
        dk_text(mx + 56, ly + 2, "이름", 0xFF6B7280, 13); dk_text(mx + mw - 150, ly + 2, "종류", 0xFF6B7280, 13);
        dk_rect(mx + 16, ly + 24, mw - 32, 1, 0xFFEEF0F3);
        Alu_PushClip(mx, ly + 26, mw, lh - 30);
        for (int i = 0; i < fm_n; i++) {
            int ry = ly + 30 + i * 36 - fm_scroll; if (ry > y + h) break;
            int hv = dk_hov(mx + 10, ry, mw - 20, 34) && dk_in(mx, ly + 26, mw, lh - 30);
            if (i == fm_sel) dk_rr(mx + 10, ry, mw - 20, 34, 8, dk_mix(dk_accent, 0xFFFFFFFF, 0.84f));
            else if (hv) dk_rr(mx + 10, ry, mw - 20, 34, 8, 0xFFF3F4F6);
            if (fm_isdir[i]) { dk_rr(mx + 24, ry + 9, 22, 17, 3, 0xFF4A90F7); dk_rr(mx + 24, ry + 7, 10, 5, 2, 0xFF2F74E6); }
            else dk_file_icon(dk_ends_ci(fm_names[i], ".html") ? DKI_HTML : dk_ends_ci(fm_names[i], ".expy") ? DKI_EXPY : DKI_FILE, mx + 20, ry + 3, 28);
            char nm[64]; dk_fit(fm_names[i], 14, mw - 260, nm, 64);
            dk_text(mx + 56, ry + 9, nm, 0xFF111827, 14);
            dk_text(mx + mw - 150, ry + 9, dk_kind(fm_names[i], fm_isdir[i]), 0xFF6B7280, 13);
            if (hv && (dk_click || dk_rclick)) clicked_item = i;
        }
        Alu_PopClip();
    } else {
        int cols = (mw - 24) / 110; if (cols < 1) cols = 1;
        Alu_PushClip(mx, ly, mw, lh - 6);
        for (int i = 0; i < fm_n; i++) {
            int cx = mx + 16 + (i % cols) * 110, cy = ly + 8 + (i / cols) * 112 - fm_scroll;
            int hv = dk_hov(cx, cy, 100, 104) && dk_in(mx, ly, mw, lh);
            if (i == fm_sel) dk_rr(cx, cy, 100, 104, 10, dk_mix(dk_accent, 0xFFFFFFFF, 0.84f)); else if (hv) dk_rr(cx, cy, 100, 104, 10, 0xFFF3F4F6);
            if (fm_isdir[i]) dk_file_icon(DKI_FOLDER, cx + 26, cy + 14, 48);
            else dk_file_icon(dk_ends_ci(fm_names[i], ".html") ? DKI_HTML : dk_ends_ci(fm_names[i], ".expy") ? DKI_EXPY : DKI_FILE, cx + 26, cy + 10, 48);
            char nm[64]; dk_fit(fm_names[i], 13, 94, nm, 64); dk_textc(cx + 50, cy + 70, nm, 0xFF111827, 13);
            if (hv && (dk_click || dk_rclick)) clicked_item = i;
        }
        Alu_PopClip();
    }
    if (fm_n == 0) dk_textc(mx + mw / 2, ly + lh / 2 - 20, "빈 폴더", 0xFF9CA3AF, 16);
    if (dk_inp && dk_in(mx, ly, mw, lh)) {
        if (clicked_item >= 0) {
            fm_sel = clicked_item;
            if (dk_click && dk_dbl(1000 + clicked_item)) { char p[200]; dk_join(p, fm_path, fm_names[clicked_item]); if (fm_isdir[clicked_item]) fm_go(p); else dk_open_file(p); }
        } else if (dk_click) fm_sel = -1;
        if (dk_rclick) {
            dk_menu_begin(APP_FILES, dk_mx, dk_my);
            if (fm_sel >= 0 && clicked_item >= 0) { dk_menu_add("열기", 1); dk_menu_add("삭제", 2); dk_menu_add("", -1); }
            dk_menu_add("새 폴더", 3); dk_menu_add("새 텍스트 문서", 4); dk_menu_add("", -1); dk_menu_add("새로 고침", 5);
            dk_menu_add(fm_grid ? "목록으로 보기" : "아이콘으로 보기", 6);
        }
    }
    if (dk_menu_owner == APP_FILES) {
        char p[200];
        if (dk_menu_pick == 1 && fm_sel >= 0) { dk_join(p, fm_path, fm_names[fm_sel]); if (fm_isdir[fm_sel]) fm_go(p); else dk_open_file(p); }
        if (dk_menu_pick == 2 && fm_sel >= 0) { dk_join(p, fm_path, fm_names[fm_sel]); Alu_FileDelete(p); fm_dirty = 1; dk_toast("삭제했습니다"); }
        if (dk_menu_pick == 3) { fm_new_name(p, "new_folder", ""); Alu_MakeDir(p); fm_dirty = 1; }
        if (dk_menu_pick == 4) { fm_new_name(p, "new_doc", ".txt"); Alu_FileWrite(p, ""); fm_dirty = 1; }
        if (dk_menu_pick == 5) fm_dirty = 1;
        if (dk_menu_pick == 6) fm_grid = !fm_grid;
    }
}

/* ============================ 문서 ============================ */
static void doc_save(void) {
    if (!doc_path[0]) { Alu_MakeDir("\\AluOS\\Home"); dk_cpy(doc_path, "\\AluOS\\Home\\doc.txt", 200); }
    Alu_FileWrite(doc_path, doc_buf); doc_dirty = 0; fm_dirty = 1; dk_toast("저장했습니다");
}
static void app_docs(int x, int y, int w, int h, int maxed, int key) {
    dk_rect(x, y, w, 52, 0xFFF7F8FA); dk_rect(x, y + 52, w, 1, 0xFFE5E7EB);
    const char* nm = doc_path; for (int i = 0; doc_path[i]; i++) if (doc_path[i] == '\\') nm = doc_path + i + 1;
    char t[96]; dk_cpy(t, doc_path[0] ? nm : "제목 없음", 80); if (doc_dirty) dk_cat(t, " \xE2\x80\xA2", 96);
    dk_file_icon(DKI_FILE, x + 14, y + 12, 28);
    dk_bold(x + 48, y + 17, t, 0xFF111827, 15);
    if (dk_button(x + w - 90, y + 11, 76, 30, "저장", 0) || (key && AluKeyboardChar == 0x13)) doc_save();
    if (dk_button(x + w - 186, y + 11, 88, 30, "새 문서", 1)) { doc_path[0] = 0; doc_buf[0] = 0; doc_dirty = 0; }
    dk_body(x, y + 53, w, h - 53, 0xFFFFFFFF, maxed);
    if (key && AluKeyboardChar != 0x13 && (AluKeyboardChar || AluKeyboardScanCode == SCAN_F2)) {
        if (AluKeyboardChar == '\t') { int n = dk_len(doc_buf); if (n < (int)sizeof(doc_buf) - 5) dk_cat(doc_buf, "    ", sizeof(doc_buf)); }
        else Alu_ProcessInput(doc_buf, sizeof(doc_buf), &dk_kr);
        if (AluKeyboardChar) doc_dirty = 1;
    }
    /* 마지막 줄 위치 계산 (커서) */
    int lines = 1; const char* last = doc_buf; for (int i = 0; doc_buf[i]; i++) if (doc_buf[i] == '\n') { lines++; last = doc_buf + i + 1; }
    int lh = 19, ah = h - 53 - 28, off = 0;
    if (lines * lh > ah) off = lines * lh - ah;
    Alu_PushClip(x + 4, y + 60, w - 8, h - 68);
    Alu_DrawString(x + 24, y + 68 - off, doc_buf, 0xFF1F2937, 16);
    if (key && ((dk_now / 530) & 1) == 0) dk_rect(x + 24 + dk_tw(last, 16) + 1, y + 68 - off + (lines - 1) * lh, 2, 18, dk_accent);
    Alu_PopClip();
    if (!doc_buf[0] && !key) dk_text(x + 24, y + 68, "여기에 글을 쓰세요", 0xFFB0B5BD, 16);
}

/* ============================ 메모 ============================ */
static void app_memo(int x, int y, int w, int h, int maxed, int key) {
    dk_body(x, y, w, h, 0xFFFDF1B4, maxed);
    if (key && (AluKeyboardChar || AluKeyboardScanCode == SCAN_F2)) { Alu_ProcessInput(dk_memo, sizeof(dk_memo), &dk_kr); memo_dirty = 1; memo_t = dk_now; }
    if (memo_dirty && dk_now - memo_t > 800) { Alu_FileWrite("\\AluOS\\memo.txt", dk_memo); memo_dirty = 0; }
    int lines = 1; const char* last = dk_memo; for (int i = 0; dk_memo[i]; i++) if (dk_memo[i] == '\n') { lines++; last = dk_memo + i + 1; }
    Alu_PushClip(x, y, w, h - 8);
    for (int i = 0; i < 30; i++) dk_rect(x + 18, y + 44 + i * 24, w - 36, 1, 0x26B08214);
    int lh = 24;
    const char* p = dk_memo; int ln = 0; char row[256];
    while (1) { int k = 0; while (p[k] && p[k] != '\n' && k < 255) { row[k] = p[k]; k++; } row[k] = 0; dk_text(x + 22, y + 22 + ln * lh, row, 0xFF3F3216, 17); ln++; if (!p[k]) break; p += k + 1; }
    if (key && ((dk_now / 530) & 1) == 0) dk_rect(x + 23 + dk_tw(last, 17), y + 22 + (lines - 1) * lh, 2, 20, 0xFFB45309);
    if (!dk_memo[0] && !key) dk_text(x + 22, y + 22, "여기를 눌러 메모하세요", 0xFFA48A43, 17);
    Alu_PopClip();
}

/* ============================ 계산기 ============================ */
static void calc_fmt(double v, char* o) {
    o[0] = 0; if (v != v) { dk_cpy(o, "오류", 32); return; }
    int neg = v < 0; if (neg) v = -v;
    if (v >= 1e15) { dk_cpy(o, neg ? "-" : "", 32); dk_cat(o, "너무 큼", 32); return; }
    unsigned long long ip = (unsigned long long)v; double fr = v - (double)ip;
    char t[32]; int n = 0; if (!ip) t[n++] = '0'; while (ip) { t[n++] = (char)('0' + ip % 10); ip /= 10; }
    int k = 0; if (neg) o[k++] = '-'; while (n) o[k++] = t[--n];
    int digits = 10 - k; if (digits > 8) digits = 8;
    if (digits > 0 && fr > 1e-12) {
        o[k++] = '.'; int st = k;
        for (int i = 0; i < digits; i++) { fr *= 10; int d = (int)fr; if (d > 9) d = 9; o[k++] = (char)('0' + d); fr -= d; }
        while (k > st && o[k - 1] == '0') k--; if (k == st) k--;
    }
    o[k] = 0;
}
static double calc_val(void) {
    double v = 0, sc = 0; int neg = 0; const char* s = calc_cur; if (*s == '-') { neg = 1; s++; }
    for (; *s; s++) { if (*s == '.') { sc = 1; continue; } if (*s < '0' || *s > '9') continue; if (sc > 0) { sc /= 10; v += (*s - '0') * sc; } else v = v * 10 + (*s - '0'); }
    return neg ? -v : v;
}
static void calc_apply(void) {
    double b = calc_val();
    if (calc_op == 4 && b == 0) { dk_cpy(calc_cur, "0으로 나눌 수 없음", 32); calc_op = 0; calc_new = 1; calc_acc = 0; return; }
    if (calc_op == 1) calc_acc += b; else if (calc_op == 2) calc_acc -= b; else if (calc_op == 3) calc_acc *= b;
    else if (calc_op == 4) calc_acc = calc_acc / b; else calc_acc = b;
    calc_fmt(calc_acc, calc_cur);
}
static void calc_press(int k) { /* 0-9 숫자, 10 '.', 11 =, 12 +, 13 -, 14 *, 15 /, 16 C, 17 ±, 18 %, 19 ← */
    if (k <= 9) { if (calc_new || dk_eq(calc_cur, "0")) { calc_cur[0] = 0; calc_new = 0; } if (dk_len(calc_cur) < 14) { char d[2] = { (char)('0' + k), 0 }; dk_cat(calc_cur, d, 32); } }
    else if (k == 10) { if (calc_new) { dk_cpy(calc_cur, "0", 32); calc_new = 0; } int has = 0; for (int i = 0; calc_cur[i]; i++) if (calc_cur[i] == '.') has = 1; if (!has) dk_cat(calc_cur, ".", 32); }
    else if (k >= 12 && k <= 15) {
        if (!calc_new || !calc_op) calc_apply(); else calc_fmt(calc_acc, calc_cur);
        calc_op = k - 11; calc_new = 1;
        static const char* on[4] = { " +", " -", " \xC3\x97", " \xC3\xB7" };
        dk_cpy(calc_hist, calc_cur, 64); dk_cat(calc_hist, on[k - 12], 64);
    }
    else if (k == 11) { if (calc_op) { char h[64]; dk_cpy(h, calc_hist, 64); char cv[32]; dk_cpy(cv, calc_cur, 32); calc_apply(); dk_cpy(calc_hist, h, 64); dk_cat(calc_hist, " ", 64); dk_cat(calc_hist, cv, 64); dk_cat(calc_hist, " =", 64); calc_op = 0; calc_new = 1; } }
    else if (k == 16) { dk_cpy(calc_cur, "0", 32); calc_acc = 0; calc_op = 0; calc_new = 1; calc_hist[0] = 0; }
    else if (k == 17) { if (calc_cur[0] == '-') { char t[32]; dk_cpy(t, calc_cur + 1, 32); dk_cpy(calc_cur, t, 32); } else if (!dk_eq(calc_cur, "0")) { char t[32] = "-"; dk_cat(t, calc_cur, 32); dk_cpy(calc_cur, t, 32); } }
    else if (k == 18) { calc_fmt(calc_val() / 100.0, calc_cur); }
    else if (k == 19) { int n = dk_len(calc_cur); if (n > 1 && !calc_new) calc_cur[n - 1] = 0; else dk_cpy(calc_cur, "0", 32); }
}
static void app_calc(int x, int y, int w, int h, int maxed, int key) {
    dk_body(x, y, w, h, 0xFFF6F7F9, maxed);
    dk_textr(x + w - 22, y + 14, calc_hist, 0xFF8A9099, 15);
    int fs = 44; while (fs > 18 && dk_tw(calc_cur, fs) > w - 40) fs -= 2;
    dk_textr(x + w - 22, y + 36 + (44 - fs), calc_cur, 0xFF111827, fs);
    static const char* lab[20] = { "C", "\xC2\xB1", "%", "\xC3\xB7", "7", "8", "9", "\xC3\x97", "4", "5", "6", "-", "1", "2", "3", "+", "\xE2\x86\x90", "0", ".", "=" };
    static const int kk[20] = { 16, 17, 18, 15, 7, 8, 9, 14, 4, 5, 6, 13, 1, 2, 3, 12, 19, 0, 10, 11 };
    int gx = x + 14, gy = y + 104, bw = (w - 28 - 24) / 4, bh = (h - 104 - 14 - 32) / 5;
    for (int i = 0; i < 20; i++) {
        int bx = gx + (i % 4) * (bw + 8), by = gy + (i / 4) * (bh + 8);
        int op = (i % 4 == 3), top = (i < 3);
        u32 bg = op ? (i == 19 ? dk_accent : 0xFFFFA43A) : (top ? 0xFFE2E5EA : 0xFFFFFFFF);
        if (i == 19) bg = dk_accent;
        if (dk_hov(bx, by, bw, bh)) bg = dk_mix(bg, 0xFF000000, 0.08f);
        dk_shadow(bx, by, bw, bh, 10, 4, 18, 1);
        dk_rr(bx, by, bw, bh, 10, bg);
        dk_textc(bx + bw / 2, by + bh / 2 - 11, lab[i], (op) ? 0xFFFFFFFF : 0xFF1F2937, 21);
        if (dk_clk(bx, by, bw, bh)) calc_press(kk[i]);
    }
    if (key) {
        int c = AluKeyboardChar;
        if (c >= '0' && c <= '9') calc_press(c - '0');
        else if (c == '.') calc_press(10); else if (c == '\r' || c == '=') calc_press(11);
        else if (c == '+') calc_press(12); else if (c == '-') calc_press(13); else if (c == '*') calc_press(14); else if (c == '/') calc_press(15);
        else if (c == 8) calc_press(19); else if (c == 'c' || c == 'C') calc_press(16);
        if (dk_key_esc()) calc_press(16);
    }
}

/* ============================ 설정 ============================ */
static const char* dk_wall_name[4] = { "노을 산", "밤하늘", "새벽 호수", "내 사진 (wallpaper.bmp)" };
static const u32 dk_accents[6] = { 0xFF3B82F6, 0xFF8B5CF6, 0xFFEC4899, 0xFFF97316, 0xFF22C55E, 0xFF14B8A6 };
static const char* dk_accent_name[6] = { "파랑", "보라", "분홍", "주황", "초록", "청록" };
static void dk_draw_thumb(int i, int x, int y) {
    if (!dk_thumb_ok[i]) return;
    for (int yy = 0; yy < DK_TH; yy++) for (int xx = 0; xx < DK_TW; xx++) {
        float cov = 1, r = 10, dx = 0, dy = 0, px = xx + 0.5f, py = yy + 0.5f;
        if (px < r) dx = r - px; else if (px > DK_TW - r) dx = px - (DK_TW - r);
        if (py < r) dy = r - py; else if (py > DK_TH - r) dy = py - (DK_TH - r);
        if (dx > 0 && dy > 0) cov = dk_cl(r - dk_sqrt(dx * dx + dy * dy) + 0.5f);
        dk_putc(x + xx, y + yy, dk_thumb[i][yy * DK_TW + xx], cov);
    }
}
static void dk_info_rows(int x, int y, int lw) {
    char t[64];
    const char* k[5] = { "운영체제", "화면", "메모리", "펌웨어", "가동 시간" };
    for (int i = 0; i < 5; i++) {
        t[0] = 0;
        if (i == 0) dk_cpy(t, "AluOS (AluDesk 1.0)", 64);
        if (i == 1) { dk_cati(t, dk_W, 64); dk_cat(t, " \xC3\x97 ", 64); dk_cati(t, dk_H, 64); }
        if (i == 2) { dk_cati(t, (int)dk_mem_mb, 64); dk_cat(t, " MB", 64); }
        if (i == 3) dk_cpy(t, dk_fw, 64);
        if (i == 4) { int s = (int)((dk_now - dk_boot_ms) / 1000); dk_cati(t, s / 60, 64); dk_cat(t, "분 ", 64); dk_cati(t, s % 60, 64); dk_cat(t, "초", 64); }
        dk_text(x, y + i * 34, k[i], 0xFF6B7280, 14); dk_text(x + lw, y + i * 34, t, 0xFF111827, 14);
        dk_rect(x, y + i * 34 + 26, 420, 1, 0xFFF0F1F3);
    }
}
static void app_settings(int x, int y, int w, int h, int maxed, int key) {
    (void)key;
    int sb = 200;
    dk_body(x, y, sb, h, 0xFFF4F5F7, maxed); dk_rect(x + sb - 10, y, 10, h, 0xFFF4F5F7); dk_rect(x + sb, y, 1, h, 0xFFE5E7EB);
    dk_bold(x + 20, y + 16, "설정", 0xFF111827, 21);
    const char* pg[4] = { "배경화면", "강조 색", "입력", "정보" };
    for (int i = 0; i < 4; i++) {
        int iy = y + 56 + i * 38;
        if (i == set_page) dk_rr(x + 8, iy, sb - 16, 32, 9, dk_mix(dk_accent, 0xFFFFFFFF, 0.82f)); else if (dk_hov(x + 8, iy, sb - 16, 32)) dk_rr(x + 8, iy, sb - 16, 32, 9, 0xFFE9EBEF);
        if (i == set_page) dk_bold(x + 22, iy + 8, pg[i], dk_mix(dk_accent, 0xFF000000, 0.25f), 14); else dk_text(x + 22, iy + 8, pg[i], 0xFF374151, 14);
        if (dk_clk(x + 8, iy, sb - 16, 32)) set_page = i;
    }
    int cx = x + sb + 28, cy = y + 22;
    dk_bold(cx, cy, pg[set_page], 0xFF111827, 20);
    cy += 46;
    if (set_page == 0) {
        int n = dk_has_bmp ? 4 : 3;
        for (int i = 0; i < n; i++) {
            int tx = cx + (i % 3) * (DK_TW + 18), ty = cy + (i / 3) * (DK_TH + 50);
            if (i == dk_wall_id) dk_rr(tx - 4, ty - 4, DK_TW + 8, DK_TH + 8, 13, dk_accent);
            else if (dk_hov(tx, ty, DK_TW, DK_TH)) dk_rr(tx - 4, ty - 4, DK_TW + 8, DK_TH + 8, 13, 0xFFD1D5DB);
            dk_draw_thumb(i, tx, ty);
            char nm[48]; dk_fit(dk_wall_name[i], 13, DK_TW, nm, 48);
            dk_text(tx + 2, ty + DK_TH + 10, nm, i == dk_wall_id ? 0xFF111827 : 0xFF4B5563, 13);
            if (dk_clk(tx, ty, DK_TW, DK_TH) && i != dk_wall_id) { dk_set_wallpaper(i); dk_toast("배경화면을 바꿨습니다"); }
        }
        dk_text(cx, y + h - 40, "\\AluOS\\wallpaper.bmp 를 넣으면 내 사진을 쓸 수 있습니다", 0xFF9CA3AF, 13);
    } else if (set_page == 1) {
        for (int i = 0; i < 6; i++) {
            int ax = cx + 26 + i * 76, ay = cy + 26;
            if (dk_accents[i] == dk_accent) dk_ring((float)ax, (float)ay, 24, 3, dk_accents[i]);
            dk_circle((float)ax, (float)ay, 18, dk_accents[i]);
            if (dk_accents[i] == dk_accent) { dk_line(ax - 7.0f, ay + 0.0f, ax - 2.0f, ay + 5.0f, 2.5f, 0xFFFFFFFF); dk_line(ax - 2.0f, ay + 5.0f, ax + 8.0f, ay - 6.0f, 2.5f, 0xFFFFFFFF); }
            dk_textc(ax, ay + 32, dk_accent_name[i], 0xFF4B5563, 13);
            if (dk_clk(ax - 24, ay - 24, 48, 48)) dk_accent = dk_accents[i];
        }
        dk_text(cx, cy + 110, "선택한 색은 단추, 선택 표시, 달력의 오늘 날짜에 쓰입니다.", 0xFF6B7280, 14);
    } else if (set_page == 2) {
        dk_text(cx, cy, "한/영 전환", 0xFF111827, 15);
        dk_text(cx, cy + 24, "F2 키 또는 상단 막대의 A / 한 단추를 누르세요.", 0xFF6B7280, 14);
        int tx = cx + 360, ty = cy + 4;
        dk_rr(tx, ty, 52, 30, 15, dk_kr ? dk_accent : 0xFFD1D5DB); dk_circle(tx + (dk_kr ? 37.0f : 15.0f), ty + 15.0f, 11, 0xFFFFFFFF);
        if (dk_clk(tx, ty, 52, 30)) dk_kr = !dk_kr;
        dk_text(cx, cy + 74, "단축키", 0xFF111827, 15);
        const char* sk[4] = { "Esc  \xE2\x80\x94  앱 서랍 / 메뉴 닫기", "바탕화면에서 글자 입력  \xE2\x80\x94  앱 서랍 검색", "제목 막대 두 번 누르기  \xE2\x80\x94  최대화", "Ctrl+S  \xE2\x80\x94  문서 저장" };
        for (int i = 0; i < 4; i++) dk_text(cx, cy + 100 + i * 26, sk[i], 0xFF4B5563, 14);
    } else {
        dk_circle(cx + 34.0f, cy + 30.0f, 30, 0xFF2E2A5A); dk_ring(cx + 34.0f, cy + 30.0f, 19, 4, 0xFFFFFFFF); dk_circle(cx + 34.0f, cy + 30.0f, 7, 0xFFFFFFFF);
        dk_bold(cx + 84, cy + 8, "AluOS", 0xFF111827, 26); dk_text(cx + 84, cy + 42, "Octobus \xC2\xB7 AluDesk 1.0", 0xFF6B7280, 14);
        dk_info_rows(cx, cy + 90, 120);
        if (dk_button(cx, cy + 270, 120, 34, "다시 시작", 1)) g_rt->ResetSystem(0, 0, 0, 0);
        if (dk_button(cx + 132, cy + 270, 120, 34, "시스템 종료", 2)) g_rt->ResetSystem(2, 0, 0, 0);
    }
}

/* ============================ 작업 관리자 ============================ */
static void app_task(int x, int y, int w, int h, int maxed, int key) {
    (void)key;
    dk_body(x, y, w, h, 0xFFFFFFFF, maxed);
    char t[64];
    int cw = (w - 56) / 3;
    const char* lab[3] = { "메모리", "초당 화면 수", "열린 창" };
    for (int i = 0; i < 3; i++) {
        int bx = x + 16 + i * (cw + 12);
        dk_rr(bx, y + 16, cw, 74, 12, 0xFFF4F5F7);
        dk_text(bx + 14, y + 28, lab[i], 0xFF6B7280, 13);
        t[0] = 0;
        if (i == 0) { dk_cati(t, (int)dk_mem_mb, 64); dk_cat(t, " MB", 64); }
        if (i == 1) { dk_cati(t, dk_fps, 64); dk_cat(t, " FPS", 64); }
        if (i == 2) { int n = 0; for (int a = 0; a < dk_app_count; a++) if (dk_win[a].used) n++; dk_cati(t, n, 64); dk_cat(t, "개", 64); }
        dk_bold(bx + 14, y + 52, t, 0xFF111827, 21);
    }
    dk_text(x + 20, y + 110, "앱", 0xFF6B7280, 13); dk_text(x + w - 230, y + 110, "상태", 0xFF6B7280, 13);
    dk_rect(x + 16, y + 132, w - 32, 1, 0xFFEEF0F3);
    int row = 0;
    for (int i = dk_zn - 1; i >= 0; i--) {
        int a = dk_z[i], ry = y + 140 + row * 44; row++;
        if (ry + 40 > y + h) break;
        if (dk_hov(x + 10, ry, w - 20, 40)) dk_rr(x + 10, ry, w - 20, 40, 8, 0xFFF6F7F9);
        dk_icon(a, x + 20, ry + 6, 28);
        dk_text(x + 60, ry + 11, dk_app_name[a], 0xFF111827, 14);
        dk_text(x + w - 230, ry + 11, dk_win[a].min ? "최소화됨" : (a == dk_top() ? "사용 중" : "실행 중"), 0xFF4B5563, 13);
        if (a != APP_TASK && dk_button(x + w - 104, ry + 6, 84, 28, "끝내기", 1)) dk_close(a);
    }
}

/* ============================ 뱀 게임 ============================ */
#define SN_W 22
#define SN_H 16
static void sn_food(void) {
    for (int t = 0; t < 200; t++) {
        int fx = (int)(dk_rand() % SN_W), fy = (int)(dk_rand() % SN_H), hit = 0;
        for (int i = 0; i < sn_len; i++) if (sn_x[i] == fx && sn_y[i] == fy) hit = 1;
        if (!hit) { sn_fx = fx; sn_fy = fy; return; }
    }
}
static void sn_reset(void) { sn_len = 4; for (int i = 0; i < 4; i++) { sn_x[i] = 8 - i; sn_y[i] = 8; } sn_dir = sn_ndir = 0; sn_score = 0; sn_over = 0; sn_food(); sn_t = dk_now; }
static void app_snake(int x, int y, int w, int h, int maxed, int key) {
    dk_body(x, y, w, h, 0xFF1E2626, maxed);
    if (!sn_len) sn_reset();
    int cs = 20, bw = SN_W * cs, bh = SN_H * cs, ox = x + (w - bw) / 2, oy = y + 44;
    char t[64] = "점수 "; dk_cati(t, sn_score, 64); dk_bold(ox, y + 12, t, 0xFFFFFFFF, 16);
    char b[64] = "최고 "; dk_cati(b, sn_best, 64); dk_textr(ox + bw, y + 13, b, 0xFF9CA3AF, 14);
    dk_rr(ox - 4, oy - 4, bw + 8, bh + 8, 10, 0xFF263131);
    for (int yy = 0; yy < SN_H; yy++) for (int xx = 0; xx < SN_W; xx++) if ((xx + yy) & 1) dk_rect(ox + xx * cs, oy + yy * cs, cs, cs, 0xFF2A3636);
    if (key) {
        int sc = AluKeyboardScanCode, c = AluKeyboardChar;
        if ((sc == SCAN_UP || c == 'w') && sn_dir != 1) sn_ndir = 3; if ((sc == SCAN_DOWN || c == 's') && sn_dir != 3) sn_ndir = 1;
        if ((sc == SCAN_LEFT || c == 'a') && sn_dir != 0) sn_ndir = 2; if ((sc == SCAN_RIGHT || c == 'd') && sn_dir != 2) sn_ndir = 0;
        if (sn_over && (c == '\r' || c == ' ')) sn_reset();
    }
    if (key && !sn_over && dk_now - sn_t > 120) {
        sn_t = dk_now; sn_dir = sn_ndir;
        int nx = sn_x[0] + (sn_dir == 0) - (sn_dir == 2), ny = sn_y[0] + (sn_dir == 1) - (sn_dir == 3);
        int dead = nx < 0 || ny < 0 || nx >= SN_W || ny >= SN_H;
        for (int i = 0; i < sn_len - 1; i++) if (sn_x[i] == nx && sn_y[i] == ny) dead = 1;
        if (dead) { sn_over = 1; if (sn_score > sn_best) sn_best = sn_score; }
        else {
            int grow = (nx == sn_fx && ny == sn_fy);
            if (grow && sn_len < 399) sn_len++;
            for (int i = sn_len - 1; i > 0; i--) { sn_x[i] = sn_x[i - 1]; sn_y[i] = sn_y[i - 1]; }
            sn_x[0] = nx; sn_y[0] = ny;
            if (grow) { sn_score += 10; sn_food(); }
        }
    } else if (!key) sn_t = dk_now;
    dk_circle(ox + sn_fx * cs + cs / 2.0f, oy + sn_fy * cs + cs / 2.0f, 7, 0xFFEF4444);
    for (int i = sn_len - 1; i >= 0; i--) dk_rr(ox + sn_x[i] * cs + 1, oy + sn_y[i] * cs + 1, cs - 2, cs - 2, 5, i == 0 ? 0xFF4ADE80 : dk_mix(0xFF22C55E, 0xFF15803D, (float)i / (sn_len + 1)));
    if (sn_over) {
        dk_rr(ox + bw / 2 - 150, oy + bh / 2 - 46, 300, 92, 14, 0xE0000000);
        dk_textc(ox + bw / 2, oy + bh / 2 - 30, "게임 오버", 0xFFFFFFFF, 22);
        dk_textc(ox + bw / 2, oy + bh / 2 + 6, "Enter 를 누르면 다시 시작", 0xFFD1D5DB, 14);
    } else if (!key) dk_textc(ox + bw / 2, oy + bh / 2 - 8, "눌러서 계속하기 (방향키 / WASD)", 0xFFD1D5DB, 15);
}

/* ============================ Cracker Browser (AluHTML.h 가 있으면) ============================ */
#ifdef ALUHTML_H
static AluDoc* br_doc = 0; static char br_url[200] = "\\AluOS\\README.html", br_addr[200] = ""; static int br_load = 1, br_scroll = 0, br_edit = 0;
static char br_hist[8][200]; static int br_hn = 0;
static void br_go(const char* p, int push) {
    if (push) { if (br_hn >= 8) { for (int i = 1; i < 8; i++) dk_cpy(br_hist[i - 1], br_hist[i], 200); br_hn = 7; } dk_cpy(br_hist[br_hn++], br_url, 200); }
    dk_cpy(br_url, p, 200); br_load = 1;
}
static void app_browser(int x, int y, int w, int h, int maxed, int key) {
    if (br_load) { if (br_doc) AluHTML_Free(br_doc); br_doc = AluHTML_LoadFile(br_url); br_scroll = 0; br_load = 0; dk_cpy(br_addr, br_url, 200); }
    dk_rect(x, y, w, 48, 0xFFF3F4F6); dk_rect(x, y + 48, w, 1, 0xFFE5E7EB);
    int bx = x + 12;
    if (dk_hov(bx, y + 9, 30, 30)) dk_rr(bx, y + 9, 30, 30, 8, 0xFFE5E7EB);
    dk_line(bx + 18.0f, y + 17.0f, bx + 11.0f, y + 24.0f, 1.8f, br_hn ? 0xFF374151 : 0xFFB0B5BD); dk_line(bx + 11.0f, y + 24.0f, bx + 18.0f, y + 31.0f, 1.8f, br_hn ? 0xFF374151 : 0xFFB0B5BD);
    if ((dk_clk(bx, y + 9, 30, 30) || (key && !br_edit && AluKeyboardChar == 8)) && br_hn) { dk_cpy(br_url, br_hist[--br_hn], 200); br_load = 1; }
    bx += 36;
    if (dk_hov(bx, y + 9, 30, 30)) dk_rr(bx, y + 9, 30, 30, 8, 0xFFE5E7EB);
    dk_ring(bx + 15.0f, y + 24.0f, 6.5f, 1.8f, 0xFF374151); dk_rect(bx + 17, y + 14, 6, 6, 0xFFF3F4F6); dk_line(bx + 17.0f, y + 16.0f, bx + 21.0f, y + 18.0f, 1.8f, 0xFF374151);
    if (dk_clk(bx, y + 9, 30, 30) || (key && AluKeyboardScanCode == 0x0F)) br_load = 1;
    int ax = bx + 40, aw = w - (ax - x) - 14;
    dk_rr(ax, y + 8, aw, 32, 16, br_edit ? 0xFFFFFFFF : 0xFFE9EBEF);
    if (br_edit) dk_rr(ax, y + 8, aw, 32, 16, dk_alpha(dk_accent, 40));
    dk_ring(ax + 18.0f, y + 23.0f, 5, 1.5f, 0xFF6B7280);
    char a[200]; dk_fit(br_addr, 14, aw - 50, a, 200); dk_text(ax + 32, y + 15, a, 0xFF1F2937, 14);
    if (br_edit && ((dk_now / 530) & 1) == 0) dk_rect(ax + 33 + dk_tw(a, 14), y + 15, 2, 18, dk_accent);
    if (dk_clk(ax, y + 8, aw, 32)) br_edit = 1;
    if (key && br_edit) {
        if (AluKeyboardChar == '\r') { br_edit = 0; br_go(br_addr, 1); }
        else if (dk_key_esc()) { br_edit = 0; dk_cpy(br_addr, br_url, 200); }
        else if (AluKeyboardChar) Alu_ProcessInput(br_addr, 190, &dk_kr);
    }
    if (!key) br_edit = 0;
    int vy = y + 49, vh = h - 49;
    if (!br_doc) {
        dk_body(x, vy, w, vh, 0xFFFFFFFF, maxed);
        dk_textc(x + w / 2, vy + vh / 2 - 30, "페이지를 열 수 없습니다", 0xFF374151, 18);
        dk_textc(x + w / 2, vy + vh / 2 + 4, br_url, 0xFF9CA3AF, 13);
        return;
    }
    Alu_PushClip(x, vy, w, vh - (maxed ? 0 : 6));
    Alu_HoverOverride = dk_inp && dk_in(x, vy, w, vh);
    int saved = AluMouseScroll, nested = AluHTML_WantsWheel(br_doc);
    if (!nested) AluMouseScroll = 0;
    int ch = AluHTML_Render(br_doc, x, vy - br_scroll, w, vh, dk_inp);
    AluMouseScroll = saved;
    Alu_HoverOverride = -1;
    Alu_PopClip();
    if (!nested && dk_inp && dk_in(x, vy, w, vh) && AluMouseScroll) br_scroll -= AluMouseScroll * 48;
    int st = AluHTML_TakeScrollTo(br_doc); if (st >= 0) br_scroll = st;
    int mxs = ch - vh; if (mxs < 0) mxs = 0; if (br_scroll > mxs) br_scroll = mxs; if (br_scroll < 0) br_scroll = 0;
    if (mxs > 0) { int th = vh * vh / (ch > 0 ? ch : 1); if (th < 30) th = 30; dk_rr(x + w - 8, vy + 4 + (vh - 8 - th) * br_scroll / mxs, 4, th, 2, 0x50000000); }
    char nav[200]; if (AluHTML_TakeLink(br_doc, nav, 200)) br_go(nav, 1);
}
#endif

/* ============================ 사진 / 준비 중인 앱 ============================ */
static void app_photo(int x, int y, int w, int h, int maxed, int key) {
    (void)key;
    dk_body(x, y, w, h, 0xFF16181C, maxed);
    if (photo_path[0]) { Alu_PushClip(x, y, w, h - 4); Alu_DrawBMP(x + 10, y + 10, photo_path); Alu_PopClip(); return; }
    dk_icon(APP_PHOTO, x + w / 2 - 40, y + h / 2 - 80, 80);
    dk_textc(x + w / 2, y + h / 2 + 16, "파일 앱에서 .bmp 그림을 두 번 누르면 여기서 열립니다", 0xFFD1D5DB, 14);
}
static void app_placeholder(int app, int x, int y, int w, int h, int maxed) {
    dk_body(x, y, w, h, 0xFFFFFFFF, maxed);
    dk_icon(app, x + w / 2 - 44, y + 34, 88);
    dk_textc(x + w / 2, y + 140, dk_app_name[app], 0xFF111827, 22);
    dk_textc(x + w / 2, y + 178, "이 앱은 .expy 로 만들어졌습니다.", 0xFF6B7280, 14);
    dk_textc(x + w / 2, y + 202, "AluApp.h 와 함께 빌드하면 바로 실행됩니다.", 0xFF6B7280, 14);
}

/* ============================ 터미널 ============================ */
static u32 tl_color(char c) {
    switch (c) {
    case 'g': return 0xFF4ADE80; case 'u': return 0xFF60A5FA; case 'y': return 0xFFFACC15; case 'r': return 0xFFF87171;
    case 'k': return 0xFF67E8F9; case 'm': return 0xFFE879F9; case 'q': return 0xFF8B949E; case 'W': return 0xFFFFFFFF;
    }
    return 0xFFD4D4D4;
}
static void tl_push(const char* s) {
    if (tl_n >= TL_MAX) { for (int i = 1; i < TL_MAX; i++) dk_cpy(tl[i - 1], tl[i], 200); tl_n = TL_MAX - 1; }
    dk_cpy(tl[tl_n++], s, 200);
}
static void tl_add(const char* s) {   /* 줄 바꿈 + 너비 맞춰 자르기 */
    char cur[200]; int cl = 0, col = 0; char color = 'w';
    cur[0] = 0;
    while (*s) {
        if (*s == '\n') { cur[cl] = 0; tl_push(cur); cl = 0; col = 0; cur[cl++] = 1; cur[cl++] = color; s++; continue; }
        if (*s == 1 && s[1]) { color = s[1]; if (cl < 196) { cur[cl++] = 1; cur[cl++] = s[1]; } s += 2; continue; }
        const char* st = s; u32 cp = DecodeUTF8(&s); if (!cp) break;
        int cells = cp < 0x1100 ? 1 : 2, n = (int)(s - st);
        if (col + cells > tl_cols || cl + n > 196) { cur[cl] = 0; tl_push(cur); cl = 0; col = 0; cur[cl++] = 1; cur[cl++] = color; }
        for (int i = 0; i < n; i++) cur[cl++] = st[i];
        col += cells;
    }
    cur[cl] = 0; tl_push(cur);
}
static void tl_disp_path(const char* p, char* o) {
    o[0] = 0;
    if (dk_starts(p, "\\AluOS\\Home")) { dk_cpy(o, "~", 200); dk_cat(o, p + 11, 200); }
    else dk_cpy(o, p, 200);
    for (int i = 0; o[i]; i++) if (o[i] == '\\') o[i] = '/';
}
static void tl_prompt(char* o) {
    char d[200]; tl_disp_path(tcwd, d);
    dk_cpy(o, "\x01guser@aluos\x01w:\x01u", 200); dk_cat(o, d, 200); dk_cat(o, "\x01w$ ", 200);
}
static void tl_resolve(const char* arg, char* out) {
    char tmp[200];
    if (!arg[0]) { dk_cpy(out, tcwd, 200); return; }
    if (arg[0] == '~') { dk_cpy(tmp, "\\AluOS\\Home", 200); dk_cat(tmp, arg + 1, 200); }
    else if (arg[0] == '/' || arg[0] == '\\') dk_cpy(tmp, arg, 200);
    else { dk_cpy(tmp, tcwd, 200); dk_cat(tmp, "\\", 200); dk_cat(tmp, arg, 200); }
    for (int i = 0; tmp[i]; i++) if (tmp[i] == '/') tmp[i] = '\\';
    /* . / .. 정리 */
    char parts[24][64]; int pn = 0; int i = 0;
    while (tmp[i]) {
        while (tmp[i] == '\\') i++;
        if (!tmp[i]) break;
        char seg[64]; int k = 0; while (tmp[i] && tmp[i] != '\\' && k < 63) seg[k++] = tmp[i++]; seg[k] = 0;
        if (dk_eq(seg, ".")) continue;
        if (dk_eq(seg, "..")) { if (pn) pn--; continue; }
        if (pn < 24) dk_cpy(parts[pn++], seg, 64);
    }
    out[0] = '\\'; out[1] = 0;
    for (int j = 0; j < pn; j++) { if (j) dk_cat(out, "\\", 200); dk_cat(out, parts[j], 200); }
}
static void tl_aluinfo(void) {
    static const char* logo[7] = { "   .-''''-.   ", "  /  .--.  \\  ", " |  ( () )  | ", "  \\  '--'  /  ", "   '-....-'   ", "              ", "              " };
    char l[200], t[64];
    for (int i = 0; i < 8; i++) {
        dk_cpy(l, "\x01k", 200); dk_cat(l, i < 7 ? logo[i] : "              ", 200);
        t[0] = 0;
        switch (i) {
        case 0: dk_cat(l, "\x01kOS: \x01wAluOS (AluDesk 1.0)", 200); break;
        case 1: dk_cat(l, "\x01kKernel: \x01wAluOS.h \xED\x97\xA4\xEB\x8D\x94 (UEFI x86_64)", 200); break;
        case 2: dk_cat(l, "\x01kFirmware: \x01w", 200); dk_cat(l, dk_fw, 200); break;
        case 3: dk_cat(l, "\x01kMemory: \x01w", 200); dk_cati(t, (int)dk_mem_mb, 64); dk_cat(l, t, 200); dk_cat(l, " MB", 200); break;
        case 4: dk_cat(l, "\x01kDisplay: \x01w", 200); dk_cati(t, dk_W, 64); dk_cat(t, "x", 64); dk_cati(t, dk_H, 64); dk_cat(l, t, 200); break;
        case 5: dk_cat(l, "\x01kShell: \x01wAluOS Terminal", 200); break;
        case 6: dk_cat(l, "\x01kFont: \x01wkr.ttf (stb_truetype)", 200); break;
        case 7: dk_cat(l, "\x02", 200); break;
        }
        tl_push(l);
    }
}
static void tl_exec(char* line) {
    char pr[200]; tl_prompt(pr); char echo[400]; dk_cpy(echo, pr, 400); dk_cat(echo, line, 400); tl_add(echo);
    while (*line == ' ') line++;
    if (!line[0]) return;
    if (thn < 16) dk_cpy(thist[thn++], line, 200); else { for (int i = 1; i < 16; i++) dk_cpy(thist[i - 1], thist[i], 200); dk_cpy(thist[15], line, 200); }
    thpos = -1;
    char cmd[64]; int k = 0; while (line[k] && line[k] != ' ' && k < 63) { cmd[k] = line[k]; k++; } cmd[k] = 0;
    char* arg = line + k; while (*arg == ' ') arg++;
    char p[200], buf[200];
    if (dk_eq(cmd, "help")) {
        tl_add("\x01WAluOS 터미널 명령");
        const char* hs[] = { "aluinfo", "시스템 정보", "ls [폴더]", "파일 목록", "cd <폴더>", "폴더 이동 (.. ~ /)", "pwd", "지금 위치",
            "cat <파일>", "파일 내용 보기", "mkdir <이름>", "폴더 만들기", "touch <이름>", "빈 파일 만들기", "rm <파일>", "지우기",
            "echo <글> [> 파일]", "글 출력 / 파일에 쓰기", "open <앱|파일>", "앱이나 파일 열기", "apps", "앱 목록", "date", "날짜와 시간",
            "clear", "화면 지우기", "reboot / shutdown", "다시 시작 / 끄기", "exit", "터미널 닫기" };
        for (int i = 0; i < 30; i += 2) { dk_cpy(buf, "  \x01g", 200); dk_cat(buf, hs[i], 200); int c = dk_mono_cols(hs[i]); while (c++ < 22) dk_cat(buf, " ", 200); dk_cat(buf, "\x01w", 200); dk_cat(buf, hs[i + 1], 200); tl_add(buf); }
    } else if (dk_eq(cmd, "aluinfo") || dk_eq(cmd, "neofetch")) tl_aluinfo();
    else if (dk_eq(cmd, "clear") || dk_eq(cmd, "cls")) { tl_n = 0; }
    else if (dk_eq(cmd, "pwd")) { tl_disp_path(tcwd, buf); tl_add(buf); }
    else if (dk_eq(cmd, "cd")) {
        tl_resolve(arg[0] ? arg : "~", p);
        if (Alu_IsDir(p)) dk_cpy(tcwd, p, 200); else { dk_cpy(buf, "\x01rcd: 폴더가 없습니다: ", 200); dk_cat(buf, arg, 200); tl_add(buf); }
    } else if (dk_eq(cmd, "ls") || dk_eq(cmd, "dir")) {
        tl_resolve(arg, p);
        char nm[32][64]; int isd[32], n = 0; Alu_GetFileList(p, nm, isd, &n);
        int colw = 16, per = tl_cols / colw; if (per < 1) per = 1;
        char row[200]; row[0] = 0; int c = 0;
        for (int i = 0; i < n; i++) {
            dk_cat(row, isd[i] ? "\x01u" : (dk_ends_ci(nm[i], ".efi") || dk_ends_ci(nm[i], ".bat") ? "\x01g" : "\x01w"), 200);
            char f[64]; dk_cpy(f, nm[i], 15); dk_cat(row, f, 200);
            int w = dk_mono_cols(f); while (w++ < colw) dk_cat(row, " ", 200);
            if (++c >= per) { tl_add(row); row[0] = 0; c = 0; }
        }
        if (c) tl_add(row);
        if (!n) tl_add("\x01q(비어 있음)");
    } else if (dk_eq(cmd, "cat")) {
        tl_resolve(arg, p); static char cb[4096]; cb[0] = 0; Alu_FileRead(p, cb, sizeof(cb));
        if (!cb[0]) { dk_cpy(buf, "\x01rcat: 읽을 수 없습니다: ", 200); dk_cat(buf, arg, 200); tl_add(buf); }
        else { for (int i = 0; cb[i]; i++) if (cb[i] == '\r') cb[i] = ' '; tl_add(cb); }
    } else if (dk_eq(cmd, "mkdir")) { tl_resolve(arg, p); Alu_MakeDir(p); fm_dirty = 1; }
    else if (dk_eq(cmd, "touch")) { tl_resolve(arg, p); Alu_FileWrite(p, ""); fm_dirty = 1; }
    else if (dk_eq(cmd, "rm") || dk_eq(cmd, "del")) { tl_resolve(arg, p); Alu_FileDelete(p); fm_dirty = 1; }
    else if (dk_eq(cmd, "echo")) {
        char* gt = 0; for (int i = 0; arg[i]; i++) if (arg[i] == '>') { gt = arg + i; break; }
        if (gt) { *gt = 0; char* fn = gt + 1; while (*fn == ' ') fn++; int e = dk_len(arg); while (e > 0 && arg[e - 1] == ' ') arg[--e] = 0; tl_resolve(fn, p); Alu_FileWrite(p, arg); fm_dirty = 1; }
        else tl_add(arg);
    } else if (dk_eq(cmd, "date")) {
        buf[0] = 0; dk_cati(buf, dk_Y, 200); dk_cat(buf, "년 ", 200); dk_cati(buf, dk_M, 200); dk_cat(buf, "월 ", 200); dk_cati(buf, dk_D, 200); dk_cat(buf, "일 (", 200);
        dk_cat(buf, dk_wday_k[dk_wday(dk_Y, dk_M, dk_D)], 200); dk_cat(buf, ") ", 200); char t[32]; dk_ampm(t, 1); dk_cat(buf, t, 200); tl_add(buf);
    } else if (dk_eq(cmd, "apps")) {
        for (int i = 0; i < dk_app_count; i++) { dk_cpy(buf, "  ", 200); dk_cat(buf, dk_app_name[i], 200); tl_add(buf); }
    } else if (dk_eq(cmd, "open")) {
        int found = -1; for (int i = 0; i < dk_app_count && found < 0; i++) if (arg[0] && dk_contains(dk_app_name[i], arg)) found = i;
        if (found >= 0) dk_open(found);
        else { tl_resolve(arg, p); dk_open_file(p); }
    } else if (dk_eq(cmd, "reboot")) g_rt->ResetSystem(0, 0, 0, 0);
    else if (dk_eq(cmd, "shutdown")) g_rt->ResetSystem(2, 0, 0, 0);
    else if (dk_eq(cmd, "exit")) dk_close(APP_TERM);
    else { dk_cpy(buf, "\x01r명령을 찾을 수 없습니다: \x01w", 200); dk_cat(buf, cmd, 200); dk_cat(buf, "\x01q  (help 로 목록 보기)", 200); tl_add(buf); }
}
static void tl_draw_line(int x, int y, const char* s, int cw, int sz) {
    if (s[0] == 2) { for (int i = 0; i < 8; i++) { static const u32 pc[8] = { 0xFF4B5563, 0xFFF87171, 0xFFA3E635, 0xFFFACC15, 0xFF60A5FA, 0xFFE879F9, 0xFF67E8F9, 0xFFFFFFFF }; dk_rect(x + 14 * cw + i * cw * 2, y + 2, cw * 2, sz, pc[i]); } return; }
    char seg[200]; int col = 0; u32 c = tl_color('w');
    while (*s) {
        if (*s == 1 && s[1]) { c = tl_color(s[1]); s += 2; continue; }
        if (*s == 2) { dk_text(x + col * cw, y, "", c, sz); s++; continue; }
        int k = 0; while (s[k] && s[k] != 1 && s[k] != 2 && k < 199) { seg[k] = s[k]; k++; } seg[k] = 0;
        col += dk_mono(x + col * cw, y, seg, c, sz, cw);
        s += k;
    }
}
static void app_term(int x, int y, int w, int h, int maxed, int key) {
    dk_rect(x, y, w, 36, 0xFF2B2F36);
    dk_rr(x + 10, y + 6, 136, 30, 8, 0xFF1E2127); dk_rect(x + 10, y + 26, 136, 10, 0xFF1E2127);
    dk_circle(x + 26.0f, y + 21.0f, 3, 0xFF9CA3AF); dk_text(x + 36, y + 13, "셸 1", 0xFFE5E7EB, 14);
    dk_line(x + 124.0f, y + 16.0f, x + 132.0f, y + 24.0f, 1.3f, 0xFF9CA3AF); dk_line(x + 132.0f, y + 16.0f, x + 124.0f, y + 24.0f, 1.3f, 0xFF9CA3AF);
    dk_line(x + 164.0f, y + 21.0f, x + 176.0f, y + 21.0f, 1.5f, 0xFF9CA3AF); dk_line(x + 170.0f, y + 15.0f, x + 170.0f, y + 27.0f, 1.5f, 0xFF9CA3AF);
    if (dk_clk(x + 118, y + 10, 20, 20)) { dk_close(APP_TERM); return; }
    if (dk_clk(x + 158, y + 8, 24, 26)) { tl_n = 0; tl_add("\x01qAluOS 터미널 \xC2\xB7 help 로 명령 보기"); }
    dk_body(x, y + 36, w, h - 36, 0xFF1E2127, maxed);
    int sz = 15, cw = 9, lh = 20;
    tl_cols = (w - 36) / cw;
    if (key) {
        int c = AluKeyboardChar, sc = AluKeyboardScanCode;
        if (c == '\r' || c == '\n') { char ln[200]; dk_cpy(ln, tin, 200); tin[0] = 0; tl_exec(ln); tl_scroll = 0; }
        else if (sc == SCAN_UP && thn) { if (thpos < 0) thpos = thn; if (thpos > 0) thpos--; dk_cpy(tin, thist[thpos], 200); }
        else if (sc == SCAN_DOWN && thpos >= 0) { thpos++; if (thpos >= thn) { thpos = -1; tin[0] = 0; } else dk_cpy(tin, thist[thpos], 200); }
        else if (c == 12) tl_n = 0;
        else if (c || sc == SCAN_F2) { if (c != '\t') Alu_ProcessInput(tin, 180, &dk_kr); tl_scroll = 0; }
    }
    if (dk_inp && dk_in(x, y + 36, w, h - 36) && AluMouseScroll) tl_scroll += AluMouseScroll * 3;
    int rows = (h - 36 - 24) / lh; if (rows < 1) rows = 1;
    int total = tl_n + 1;
    int maxs = total - rows; if (maxs < 0) maxs = 0;
    if (tl_scroll > maxs) tl_scroll = maxs; if (tl_scroll < 0) tl_scroll = 0;
    int first = total - rows - tl_scroll; if (first < 0) first = 0;
    Alu_PushClip(x, y + 36, w, h - 40);
    int ty = y + 50;
    for (int i = first; i < total && i < first + rows; i++) {
        if (i < tl_n) tl_draw_line(x + 18, ty, tl[i], cw, sz);
        else {
            char pr[200]; tl_prompt(pr); char full[400]; dk_cpy(full, pr, 400); dk_cat(full, tin, 400);
            tl_draw_line(x + 18, ty, full, cw, sz);
            char plain[400]; int k = 0; for (const char* q = full; *q; q++) { if (*q == 1 && q[1]) { q++; continue; } plain[k++] = *q; } plain[k] = 0;
            int cc = dk_mono_cols(plain);
            if (!key || ((dk_now / 530) & 1) == 0) { if (key) dk_rect(x + 18 + cc * cw + 1, ty + 1, cw - 1, lh - 3, 0xFFD4D4D4); else dk_rr(x + 18 + cc * cw + 1, ty + 1, cw - 1, lh - 3, 1, 0x60D4D4D4); }
        }
        ty += lh;
    }
    Alu_PopClip();
}

/* ============================ 앱 연결 ============================ */
static void dk_app_opened(int app) {
    if (app == APP_FILES) fm_dirty = 1;
    if (app == APP_TERM && tl_n == 0) tl_add("\x01WAluOS\x01q 1.0  \xC2\xB7  AluDesk \xC2\xB7 UEFI x86_64  \xC2\xB7  \x01khelp\x01w 로 명령 보기");
    if (app == APP_SNAKE) sn_reset();
#ifdef ALUHTML_H
    if (app == APP_BROWSER) br_load = 1;
#endif
}
static void dk_app_closed(int app) {
    if (app == APP_MEMO && memo_dirty) { Alu_FileWrite("\\AluOS\\memo.txt", dk_memo); memo_dirty = 0; }
    if (app == APP_PHOTO) photo_path[0] = 0;
}
static void dk_app_draw(int app, int x, int y, int w, int h, int maxed, int key) {
    switch (app) {
    case APP_FILES: app_files(x, y, w, h, maxed, key); break;
    case APP_TERM: app_term(x, y, w, h, maxed, key); break;
    case APP_DOCS: app_docs(x, y, w, h, maxed, key); break;
    case APP_MEMO: app_memo(x, y, w, h, maxed, key); break;
    case APP_CALC: app_calc(x, y, w, h, maxed, key); break;
    case APP_SETTINGS: app_settings(x, y, w, h, maxed, key); break;
    case APP_TASK: app_task(x, y, w, h, maxed, key); break;
    case APP_SNAKE: app_snake(x, y, w, h, maxed, key); break;
    case APP_PHOTO: app_photo(x, y, w, h, maxed, key); break;
#ifdef ALUHTML_H
    case APP_BROWSER: app_browser(x, y, w, h, maxed, key); break;
#endif
    default:
        if (app >= APP_BUILTIN_COUNT && dk_app_fn[app]) { dk_body(x, y, w, h, 0xFFFFFFFF, maxed); dk_app_fn[app](x, y, w, h); }
        else app_placeholder(app, x, y, w, h, maxed);
    }
}

/* ============================ 창 그리기 ============================ */
static void dk_draw_window(int app, int key) {
    int x, y, w, h; dk_wrect(app, &x, &y, &w, &h);
    int mx = dk_win[app].max;
    if (!mx) { dk_shadow(x, y, w, h, 12, 26, 70, 8); dk_rr(x - 1, y - 1, w + 2, h + 2, 12, 0x22000000); }
    dk_rr(x, y, w, DK_TITLE_H + 14, mx ? 0 : 11, 0xFFFFFFFF);
    dk_rect(x, y + DK_TITLE_H, w, 1, 0xFFE9EAEC);
    dk_icon(app, x + 12, y + 10, 18);
    dk_text(x + 38, y + 11, dk_app_name[app], key ? 0xFF1F2937 : 0xFF6B7280, 14);
    /* 단추: 최소화 · 최대화 · 닫기 */
    int bx = x + w - 138;
    for (int i = 0; i < 3; i++) {
        int cx = bx + i * 46, hv = dk_hov(cx, y + 4, 44, 30);
        if (hv) dk_rr(cx + 2, y + 5, 40, 28, 7, i == 2 ? 0xFFE81123 : 0xFFEDEEF0);
        u32 ic = (hv && i == 2) ? 0xFFFFFFFF : 0xFF3F4650;
        float c0 = cx + 22.0f, c1 = y + 19.0f;
        if (i == 0) dk_line(c0 - 6, c1, c0 + 6, c1, 1.4f, ic);
        if (i == 1) { if (mx) { dk_rr((int)c0 - 4, (int)c1 - 6, 10, 10, 2, ic); dk_rr((int)c0 - 3, (int)c1 - 5, 8, 8, 1, hv ? 0xFFEDEEF0 : 0xFFFFFFFF); dk_rr((int)c0 - 6, (int)c1 - 3, 10, 10, 2, ic); dk_rr((int)c0 - 5, (int)c1 - 2, 8, 8, 1, hv ? 0xFFEDEEF0 : 0xFFFFFFFF); }
                      else { dk_rr((int)c0 - 6, (int)c1 - 6, 12, 12, 2, ic); dk_rr((int)c0 - 5, (int)c1 - 5, 10, 10, 1, hv ? 0xFFEDEEF0 : 0xFFFFFFFF); } }
        if (i == 2) { dk_line(c0 - 5.5f, c1 - 5.5f, c0 + 5.5f, c1 + 5.5f, 1.4f, ic); dk_line(c0 + 5.5f, c1 - 5.5f, c0 - 5.5f, c1 + 5.5f, 1.4f, ic); }
        if (dk_click && hv) {
            dk_click = 0;
            if (i == 0) dk_minimize(app);
            if (i == 1) dk_win[app].max = !dk_win[app].max;
            if (i == 2) { dk_close(app); return; }
        }
    }
    /* 제목 막대 끌기 / 두 번 눌러 최대화 */
    if (dk_click && dk_hov(x, y, w - 140, DK_TITLE_H)) {
        if (dk_dbl(5000 + app)) dk_win[app].max = !dk_win[app].max;
        else {
            if (dk_win[app].max) { dk_win[app].max = 0; dk_win[app].x = dk_mx - dk_win[app].w / 2; dk_win[app].y = DK_BAR_H + 4; }
            dk_drag = app; dk_drag_mode = 1; dk_drag_ox = dk_mx - dk_win[app].x; dk_drag_oy = dk_my - dk_win[app].y;
        }
        dk_click = 0;
    }
    /* 크기 조절 (오른쪽 아래) */
    if (!mx && dk_click && dk_hov(x + w - 16, y + h - 16, 16, 16)) { dk_drag = app; dk_drag_mode = 2; dk_drag_ox = dk_mx - w; dk_drag_oy = dk_my - h; dk_click = 0; }
    dk_body(x, y + DK_TITLE_H + 1, w, h - DK_TITLE_H - 1, 0xFFFFFFFF, mx);
    Alu_PushClip(x, y + DK_TITLE_H + 1, w, h - DK_TITLE_H - 1);
    dk_app_draw(app, x, y + DK_TITLE_H + 1, w, h - DK_TITLE_H - 1, mx, key);
    Alu_PopClip();
}

/* ============================ 상단 막대 ============================ */
static int dk_drawer = 0; static char dk_q[64] = "";
static void dk_draw_logo(float cx, float cy, float r, u32 ring) {
    dk_circle(cx, cy, r, 0xFF2E2A5A); dk_ring(cx, cy, r * 0.62f, r * 0.2f, ring); dk_circle(cx, cy, r * 0.25f, ring);
}
static void dk_topbar(void) {
    u32 fg = dk_bar_light ? 0xFF1F2937 : 0xFFFFFFFF;
    if (dk_drawer) dk_rect(0, 0, dk_W, DK_BAR_H, 0x30FFFFFF);
    else dk_rr_ex(0, 0, dk_W, DK_BAR_H, 0, DK_GLASS, dk_bar_light ? 0x9EFFFFFF : 0x6E2A1A12, 0xFF000000);
    if (dk_drawer) fg = 0xFF1F2937;
    dk_rect(0, DK_BAR_H - 1, dk_W, 1, dk_bar_light ? 0x18000000 : 0x18FFFFFF);
    dk_draw_logo(21, 16, 9, 0xFFFFFFFF);
    if (dk_clk(8, 2, 28, 28)) {
        dk_menu_begin(-3, 10, 34); dk_menu_add("AluOS 정보", 1); dk_menu_add("설정", 2); dk_menu_add("작업 관리자", 3); dk_menu_add("", -1); dk_menu_add("다시 시작", 4); dk_menu_add("시스템 종료", 5);
    }
    int top = dk_top();
    const char* nm = (top >= 0 && !dk_drawer) ? dk_app_name[top] : (dk_drawer ? "앱 서랍" : "데스크톱");
    dk_bold(42, 8, nm, fg, 14);
    int wx = 42 + dk_tw(nm, 14) + 20;
    if (dk_hov(wx - 8, 4, 36, 24)) dk_rr(wx - 8, 4, 36, 24, 6, dk_bar_light || dk_drawer ? 0x18000000 : 0x26FFFFFF);
    dk_text(wx, 8, "창", dk_alpha(fg, 210), 14);
    if (dk_clk(wx - 8, 4, 36, 24)) {
        dk_menu_begin(-4, wx - 8, 34);
        int n = 0; for (int i = dk_zn - 1; i >= 0; i--) { dk_menu_add(dk_app_name[dk_z[i]], 100 + dk_z[i]); n++; }
        if (n) dk_menu_add("", -1);
        dk_menu_add("모두 최소화", 1); dk_menu_add("모두 닫기", 2);
    }
    /* 오른쪽 */
    char d[64] = ""; char t[32];
    dk_cati(d, dk_M, 64); dk_cat(d, "월 ", 64); dk_cati(d, dk_D, 64); dk_cat(d, "일 (", 64); dk_cat(d, dk_wday_k[dk_wday(dk_Y, dk_M, dk_D)], 64); dk_cat(d, ")  ", 64);
    dk_ampm(t, 0); dk_cat(d, t, 64);
    int rx = dk_W - 20; dk_textr(rx, 8, d, fg, 13);
    int sx = rx - dk_tw(d, 13) - 30;
    for (int i = 0; i < 4; i++) dk_rect(sx + i * 4, 22 - (i + 1) * 3 - 1, 3, (i + 1) * 3 + 1, fg);
    int bxx = sx - 30;
    dk_rr(bxx, 8, 20, 16, 4, dk_alpha(fg, 215));
    dk_textc(bxx + 10, 9, dk_kr ? "한" : "A", (dk_bar_light || dk_drawer) ? 0xFFFFFFFF : 0xFF3A2A20, 11);
    if (dk_clk(bxx - 2, 4, 24, 24)) dk_kr = !dk_kr;
    int qx = bxx - 30;
    dk_ring(qx + 7.0f, 14.5f, 5.5f, 1.8f, fg); dk_line(qx + 11.0f, 18.5f, qx + 15.5f, 23.0f, 2.0f, fg);
    if (dk_clk(qx - 4, 4, 26, 24)) { dk_drawer = !dk_drawer; dk_q[0] = 0; }
}

/* ============================ 바탕화면 ============================ */
typedef struct { const char* name; int kind; const char* path; int app; } DkDeskItem;
static DkDeskItem dk_items[4] = {
    { "AluOSHD", DKI_DRIVE, "\\", -1 },
    { "내 파일", DKI_FOLDER, "\\AluOS\\Home", -1 },
    { "README.html", DKI_HTML, "\\AluOS\\README.html", -1 },
    { "블록월드.expy", DKI_EXPY, "", APP_BLOCKWORLD },
};
static int dk_item_sel = -1;
static void dk_desktop(void) {
    int hit = -1;
    for (int i = 0; i < 4; i++) {
        int y = 50 + i * 88, x = 10;
        int hv = dk_hov(x, y, 88, 82);
        if (i == dk_item_sel) dk_rr(x, y, 88, 82, 10, 0x40FFFFFF); else if (hv) dk_rr(x, y, 88, 82, 10, 0x22FFFFFF);
        dk_file_icon(dk_items[i].kind, x + 22, y + 4, 44);
        char nm[64]; dk_fit(dk_items[i].name, 12, 86, nm, 64);
        dk_shadow_text(x + 44 - dk_tw(nm, 12) / 2, y + 56, nm, 0xFFFFFFFF, 12);
        if (hv) hit = i;
    }
    if (dk_click && dk_inp) {
        if (hit >= 0) {
            dk_item_sel = hit;
            if (dk_dbl(9000 + hit)) { if (dk_items[hit].app >= 0) dk_open(dk_items[hit].app); else dk_open_file(dk_items[hit].path); }
        } else dk_item_sel = -1;
    }
    /* 위젯 */
    int wx = dk_W - 296, ww = 280;
    u32 tint = dk_wid_light ? 0x80FFFFFF : 0x58201410;
    u32 fg = dk_wid_light ? 0xFF1F2937 : 0xFFFFFFFF, fg2 = dk_wid_light ? 0xFF4B5563 : 0xD0FFFFFF;
    char t[64];
    dk_shadow(wx, 46, ww, 100, 18, 14, 34, 4); dk_glass(wx, 46, ww, 100, 18, tint);
    dk_rr(wx, 46, ww, 100, 18, dk_wid_light ? 0x20FFFFFF : 0x10FFFFFF);
    dk_ampm(t, 0); dk_bold(wx + 20, 58, t, fg, 38);
    t[0] = 0; dk_cati(t, dk_M, 64); dk_cat(t, "월 ", 64); dk_cati(t, dk_D, 64); dk_cat(t, "일 ", 64); dk_cat(t, dk_wday_k[dk_wday(dk_Y, dk_M, dk_D)], 64); dk_cat(t, "요일", 64);
    dk_text(wx + 22, 114, t, fg2, 13);
    /* 달력 */
    int cy = 158;
    dk_shadow(wx, cy, ww, 200, 18, 14, 34, 4); dk_glass(wx, cy, ww, 200, 18, tint);
    t[0] = 0; dk_cati(t, dk_Y, 64); dk_cat(t, "년 ", 64); dk_cati(t, dk_M, 64); dk_cat(t, "월", 64);
    dk_bold(wx + 18, cy + 12, t, fg, 15);
    for (int i = 0; i < 7; i++) dk_textc(wx + 30 + i * 36, cy + 39, dk_wday_k[i], i == 0 ? 0xFFF87171 : fg2, 11);
    int first = dk_wday(dk_Y, dk_M, 1), nd = dk_mdays(dk_Y, dk_M);
    for (int d = 1; d <= nd; d++) {
        int k = first + d - 1, c = k % 7, r = k / 7;
        int dx = wx + 30 + c * 36, dy = cy + 60 + r * 22;
        char s[4]; dk_itoa(d, s);
        if (d == dk_D) { dk_circle((float)dx, dy + 6.5f, 11, dk_accent); dk_textc(dx, dy, s, 0xFFFFFFFF, 12); dk_textc(dx + 1, dy, s, 0xFFFFFFFF, 12); }
        else dk_textc(dx, dy, s, c == 0 ? (dk_wid_light ? 0xFFDC2626 : 0xFFF87171) : fg, 12);
    }
    /* 메모 */
    int my = 370;
    dk_shadow(wx, my, ww, 104, 18, 14, 34, 4);
    dk_rr(wx, my, ww, 104, 18, dk_hov(wx, my, ww, 104) ? 0xFFFAE38C : 0xFFF8DD7A);
    dk_bold(wx + 18, my + 12, "메모", 0xFF3F3216, 14);
    if (dk_memo[0]) {
        const char* p = dk_memo; char row[128];
        for (int ln = 0; ln < 3 && *p; ln++) { int k = 0; while (p[k] && p[k] != '\n' && k < 120) { row[k] = p[k]; k++; } row[k] = 0; char f[128]; dk_fit(row, 13, ww - 36, f, 128); dk_text(wx + 18, my + 38 + ln * 19, f, 0xFF5B4A1E, 13); p += k; if (*p) p++; }
    } else dk_text(wx + 18, my + 38, "여기를 눌러 메모하세요", 0xFF6B5A2E, 13);
    if (dk_clk(wx, my, ww, 104)) dk_open(APP_MEMO);
    if (dk_rclick && dk_inp && hit < 0) {
        dk_menu_begin(-2, dk_mx, dk_my);
        dk_menu_add("배경화면 바꾸기", 1); dk_menu_add("터미널 열기", 2); dk_menu_add("파일 열기", 3); dk_menu_add("", -1); dk_menu_add("AluOS 정보", 4);
    }
}

/* ============================ Dock ============================ */
static int dk_pin[16], dk_pinn = 0;
static int dk_is_pinned(int a) { for (int i = 0; i < dk_pinn; i++) if (dk_pin[i] == a) return 1; return 0; }
static void dk_toggle_pin(int a) {
    if (dk_is_pinned(a)) { int k = 0; for (int i = 0; i < dk_pinn; i++) if (dk_pin[i] != a) dk_pin[k++] = dk_pin[i]; dk_pinn = k; dk_toast("Dock 에서 뺐습니다"); }
    else if (dk_pinn < 16) { dk_pin[dk_pinn++] = a; dk_toast("Dock 에 고정했습니다"); }
}
static int dk_dock_items(int* it, int* sep) {
    int n = 0; it[n++] = APP_DRAWER;
    for (int i = 0; i < dk_pinn; i++) it[n++] = dk_pin[i];
    *sep = n;
    for (int a = 0; a < dk_app_count; a++) if (dk_win[a].used && !dk_is_pinned(a) && n < 30) it[n++] = a;
    return n;
}
static void dk_dock_rect(int* x, int* y, int* w, int* h) {
    int it[32], sep; int n = dk_dock_items(it, &sep);
    *w = 20 + n * 56 + (n > sep ? 14 : 0); *h = 66; *x = (dk_W - *w) / 2; *y = dk_H - 76;
}
static int dk_tip_app = -2; static int dk_tip_x = 0, dk_tip_y = 0;
static void dk_dock(void) {
    int x, y, w, h; dk_dock_rect(&x, &y, &w, &h);
    int it[32], sep; int n = dk_dock_items(it, &sep);
    dk_shadow(x, y, w, h, 20, 18, 50, 6);
    dk_glass(x, y, w, h, 20, dk_drawer ? 0xB0FFFFFF : 0x78E8E8EE);
    dk_rr(x, y, w, h, 20, 0x14FFFFFF);
    int cx = x + 10; dk_tip_app = -2;
    for (int i = 0; i < n; i++) {
        if (i == sep && n > sep) { dk_rect(cx + 6, y + 14, 1, h - 28, 0x30000000); cx += 14; }
        int a = it[i], ix = cx + 5, iy = y + 10;
        int hv = dk_hov(cx, y, 56, h);
        if (hv) { dk_rr(cx + 2, y + 7, 52, 52, 14, 0x40FFFFFF); dk_tip_app = a; dk_tip_x = cx + 28; dk_tip_y = y; }
        if (a == APP_DRAWER && dk_drawer) dk_rr(cx + 2, y + 7, 52, 52, 14, 0x60FFFFFF);
        dk_icon(a, ix, iy, 46);
        if (a != APP_DRAWER && a < dk_app_count && dk_win[a].used) dk_rr(cx + 22, y + h - 6, 12, 3, 2, a == dk_top() ? dk_accent : 0x90303030);
        if (dk_click && hv) {
            if (a == APP_DRAWER) { dk_drawer = !dk_drawer; dk_q[0] = 0; }
            else {
                dk_drawer = 0;
                if (dk_win[a].used && dk_top() == a && !dk_win[a].min) dk_minimize(a); else dk_open(a);
            }
        }
        if (dk_rclick && hv && a != APP_DRAWER) {
            dk_menu_begin(-5, cx, y - 10);
            dk_menu_add(dk_is_pinned(a) ? "Dock 에서 빼기" : "Dock 에 고정", 1000 + a);
            if (dk_win[a].used) dk_menu_add("닫기", 2000 + a); else dk_menu_add("열기", 3000 + a);
            dk_menu.y = y - dk_menu_h() - 8;
        }
        cx += 56;
    }
}
static void dk_tooltip(void) {
    if (dk_tip_app == -2 || dk_menu.open) return;
    const char* t = dk_tip_app == APP_DRAWER ? "앱 서랍" : dk_app_name[dk_tip_app];
    int tw = dk_tw(t, 13) + 22, tx = dk_tip_x - tw / 2, ty = dk_tip_y - 40;
    dk_shadow(tx, ty, tw, 28, 8, 8, 40, 2);
    dk_rr(tx, ty, tw, 28, 8, 0xFFFFFFFF);
    float tri[] = { dk_tip_x - 6.0f, ty + 27.0f, dk_tip_x + 6.0f, ty + 27.0f, (float)dk_tip_x, ty + 33.0f }; dk_poly(tri, 3, 0xFFFFFFFF);
    dk_text(tx + 11, ty + 6, t, 0xFF1F2937, 13);
}

/* ============================ 앱 서랍 ============================ */
static void dk_drawer_draw(int key) {
    dk_blit_blur(0x38FFFFFF);
    int sw = 560, sx = (dk_W - sw) / 2, sy = 66;
    dk_shadow(sx, sy, sw, 48, 24, 16, 40, 6);
    dk_rr(sx, sy, sw, 48, 24, 0xFFFFFFFF);
    dk_ring(sx + 27.0f, sy + 22.0f, 7, 2, 0xFF4B5563); dk_line(sx + 32.0f, sy + 27.0f, sx + 37.0f, sy + 32.0f, 2.2f, 0xFF4B5563);
    if (dk_q[0]) { dk_text(sx + 48, sy + 14, dk_q, 0xFF111827, 16); if (((dk_now / 530) & 1) == 0) dk_rect(sx + 49 + dk_tw(dk_q, 16), sy + 13, 2, 21, dk_accent); }
    else { dk_text(sx + 48, sy + 14, "앱 찾기 \xC2\xB7 바로 입력하세요", 0xFF8A9099, 15); if (((dk_now / 530) & 1) == 0) dk_rect(sx + 47, sy + 13, 2, 21, dk_accent); }
    int list[DK_MAX_APPS], n = 0;
    for (int i = 0; i < dk_app_count; i++) { int a = dk_drawer_order[i]; if (dk_contains(dk_app_name[a], dk_q)) list[n++] = a; }
    if (key) {
        if (AluKeyboardChar == '\r') { if (n) { dk_open(list[0]); dk_drawer = 0; } }
        else if (AluKeyboardChar || AluKeyboardScanCode == SCAN_F2) Alu_ProcessInput(dk_q, 60, &dk_kr);
    }
    int cols = 7, cw = 132, gx = (dk_W - cols * cw) / 2, gy = 164;
    for (int i = 0; i < n; i++) {
        int a = list[i], cx = gx + (i % cols) * cw, cy = gy + (i / cols) * 118;
        int hv = dk_hov(cx + 10, cy - 6, cw - 20, 108);
        if (hv) dk_rr(cx + 10, cy - 6, cw - 20, 108, 16, 0x40FFFFFF);
        dk_shadow(cx + 34, cy, 64, 64, 15, 10, 36, 4);
        dk_icon(a, cx + 34, cy, 64);
        char nm[64]; dk_fit(dk_app_name[a], 13, cw - 8, nm, 64);
        dk_textc(cx + cw / 2, cy + 74, nm, 0xFF1F2937, 13);
        if (dk_click && hv) { dk_open(a); dk_drawer = 0; dk_click = 0; }
        if (dk_rclick && hv) { dk_toggle_pin(a); dk_rclick = 0; }
    }
    if (!n) dk_textc(dk_W / 2, gy + 40, "찾는 앱이 없습니다", 0xFF4B5563, 16);
    dk_textc(dk_W / 2, dk_H - 104, "오른쪽 단추: Dock 에 고정 / 해제", 0xFF6B7280, 11);
    if (dk_click && dk_inp && !dk_in(sx, sy, sw, 48)) dk_drawer = 0;   /* 빈 곳 누르면 닫기 */
}

/* ============================ 메뉴 / 알림 그리기 ============================ */
static void dk_menu_draw(void) {
    if (!dk_menu.open) return;
    int w = dk_menu_w(), h = dk_menu_h(), x = dk_menu.x, y = dk_menu.y;
    dk_shadow(x, y, w, h, 12, 18, 50, 6);
    dk_rr(x, y, w, h, 12, 0xFFFFFFFF);
    int iy = y + 6;
    for (int i = 0; i < dk_menu.n; i++) {
        if (dk_menu.id[i] < 0) { dk_rect(x + 12, iy + 4, w - 24, 1, 0xFFE5E7EB); iy += 9; continue; }
        if (dk_in(x + 6, iy, w - 12, 32)) dk_rr(x + 6, iy, w - 12, 32, 8, dk_mix(dk_accent, 0xFFFFFFFF, 0.85f));
        dk_text(x + 18, iy + 7, dk_menu.item[i], 0xFF1F2937, 14);
        iy += 32;
    }
}
static int dk_menu_hit(void) {   /* 마우스 아래 메뉴 항목 번호 (-1 없음) */
    int w = dk_menu_w(), iy = dk_menu.y + 6;
    for (int i = 0; i < dk_menu.n; i++) {
        if (dk_menu.id[i] < 0) { iy += 9; continue; }
        if (dk_in(dk_menu.x + 6, iy, w - 12, 32)) return i;
        iy += 32;
    }
    return -1;
}
static void dk_toast_draw(void) {
    if (dk_now > dk_toast_t) return;
    int tw = dk_tw(dk_toast_msg, 14) + 36, tx = (dk_W - tw) / 2, ty = dk_H - 126;
    dk_shadow(tx, ty, tw, 36, 18, 10, 40, 3);
    dk_rr(tx, ty, tw, 36, 18, 0xEE24262B);
    dk_textc(dk_W / 2, ty + 9, dk_toast_msg, 0xFFFFFFFF, 14);
}

/* ============================ 공개 API ============================ */
#ifdef ALUHTML_H
void br_go_ext(const char* p) { br_go(p, 1); dk_open(APP_BROWSER); }
#endif
int Desk_AddApp(const char* name, u32 color, DkAppFn fn) {
    if (dk_app_count >= DK_MAX_APPS) return -1;
    int id = dk_app_count++;
    dk_app_name[id] = name; dk_app_color[id] = color; dk_app_fn[id] = fn;
    dk_drawer_order[id] = id;
    return id;
}
void Desk_OpenApp(int id) { dk_open(id); }
void Desk_Toast(const char* msg) { dk_toast(msg); }

void Desk_Init(EFI_ST* st) {
    dk_st = st; dk_W = (int)AluScreenWidth; dk_H = (int)AluScreenHeight;
    u64 t0 = DK_RDTSC(); g_bs->Stall(20000); u64 t1 = DK_RDTSC();
    dk_tpm = (t1 - t0) / 20; if (!dk_tpm) dk_tpm = 1;
    dk_now = dk_ms(); dk_boot_ms = dk_now; dk_rng = (u32)t1;
    /* 펌웨어 이름 */
    if (st && st->V1) { CHAR16* fv = (CHAR16*)st->V1; int i = 0; while (fv[i] && i < 60) { dk_fw[i] = fv[i] < 128 ? (char)fv[i] : '?'; i++; } dk_fw[i] = 0; }
    /* 메모리 크기 */
    {
        static u8 mm[49152]; UINTN sz = sizeof(mm), key = 0, ds = 0; u32 ver = 0;
        if (g_bs->GetMemoryMap(&sz, mm, &key, &ds, &ver) == 0 && ds) {
            u64 pages = 0;
            for (UINTN o = 0; o + ds <= sz; o += ds) { u32 type = *(u32*)(mm + o); u64 np = *(u64*)(mm + o + 24); if (type >= 1 && type <= 7) pages += np; }
            dk_mem_mb = pages * 4096 / (1024 * 1024);
        }
    }
    dk_wall = (u32*)efi_malloc((u64)dk_W * dk_H * 4);
    dk_blur = (u32*)efi_malloc((u64)dk_W * dk_H * 4);
    Alu_MakeDir("\\AluOS"); Alu_MakeDir("\\AluOS\\Home");
    {
        static char tmp[64]; tmp[0] = 0; Alu_FileRead("\\AluOS\\README.html", tmp, 64);
        if (!tmp[0]) Alu_FileWrite("\\AluOS\\README.html",
            "<!DOCTYPE html>\n<html><head><title>AluOS</title>\n<style>\nbody{margin:0;background:#f4f5f7;color:#1f2937}\n.hero{background:#2e2a5a;color:#fff;padding:36px 40px}\n.hero h1{font-size:34px;margin:0 0 8px 0}\n.hero p{color:#c7c3f0;margin:0}\n.cards{display:flex;flex-wrap:wrap;gap:16px;padding:24px 40px}\n.card{background:#fff;border-radius:14px;padding:18px 20px;width:200px;border:1px solid #e5e7eb}\n.card h3{margin:0 0 6px 0;font-size:17px;color:#3b82f6}\n.card p{margin:0;font-size:14px;color:#4b5563}\n.foot{padding:0 40px 30px 40px;font-size:13px;color:#6b7280}\n</style></head>\n<body>\n<div class=hero><h1>AluOS</h1><p>C 헤더 파일로 만드는 UEFI 운영체제 &middot; Octobus</p></div>\n<div class=cards>\n<div class=card><h3>AluOS.h</h3><p>화면, 마우스, 키보드, 한글 글꼴, 파일</p></div>\n<div class=card><h3>AluDesk.h</h3><p>상단 막대, Dock, 앱 서랍, 창 관리자, 기본 앱</p></div>\n<div class=card><h3>AluHTML.h</h3><p>HTML/CSS 렌더러 &mdash; 지금 이 페이지를 그리는 엔진</p></div>\n</div>\n<p class=foot>이 파일은 \\\\AluOS\\\\README.html 입니다. 고쳐서 저장하면 바로 바뀝니다.</p>\n</body></html>\n");
    }
    Alu_FileRead("\\AluOS\\memo.txt", dk_memo, sizeof(dk_memo));
    for (int i = 0; i < 4; i++) { dk_thumb[i] = (u32*)efi_malloc(DK_TW * DK_TH * 4); dk_thumb_ok[i] = 0; }
    for (int i = 0; i < 3; i++) if (dk_thumb[i]) { dk_gen_wall(dk_thumb[i], DK_TW, DK_TH, i); dk_thumb_ok[i] = 1; }
    if (dk_thumb[3] && dk_load_bmp_wall(dk_thumb[3], DK_TW, DK_TH)) { dk_thumb_ok[3] = 1; dk_has_bmp = 1; }
    dk_set_wallpaper(dk_has_bmp ? 3 : 0);
    dk_pinn = 0; dk_pin[dk_pinn++] = APP_FILES; dk_pin[dk_pinn++] = APP_BROWSER; dk_pin[dk_pinn++] = APP_DOCS; dk_pin[dk_pinn++] = APP_TERM; dk_pin[dk_pinn++] = APP_SETTINGS;
    dk_fps_t = dk_now;
}

void Desk_Frame(void) {
    Alu_Begin(0xFF000000);
    dk_now = dk_ms();
    dk_fcount++; if (dk_now - dk_fps_t >= 1000) { dk_fps = dk_fcount; dk_fcount = 0; dk_fps_t = dk_now; }
    static u64 tt = 0; if (dk_now - tt > 500 || !tt) { Alu_GetTime(&dk_Y, &dk_M, &dk_D, &dk_h, &dk_m, &dk_s); tt = dk_now; if (dk_M < 1) dk_M = 1; }
    dk_mx = (int)AluMouseX; dk_my = (int)AluMouseY; dk_click = AluMouseClick; dk_down = AluMouseDown; dk_rclick = AluMouseRightClick;
    dk_menu_owner = -1; dk_menu_pick = -1;

    /* 창 끌기 / 크기 조절 */
    if (dk_drag >= 0) {
        if (dk_down && dk_win[dk_drag].used) {
            DkWin* w = &dk_win[dk_drag];
            if (dk_drag_mode == 1) { w->x = dk_mx - dk_drag_ox; w->y = dk_my - dk_drag_oy; if (w->y < DK_BAR_H) w->y = DK_BAR_H; if (w->y > dk_H - 60) w->y = dk_H - 60; }
            else { w->w = dk_mx - dk_drag_ox; w->h = dk_my - dk_drag_oy; if (w->w < 320) w->w = 320; if (w->h < 220) w->h = 220; }
        } else dk_drag = -1;
        dk_click = 0; dk_rclick = 0;
    }

    /* 마우스가 어느 층 위에 있는지 */
    enum { L_DESK, L_WIN, L_DRAWER, L_BAR, L_DOCK, L_MENU };
    int L = L_DESK, hitwin = -1;
    int dx, dy, dw, dh; dk_dock_rect(&dx, &dy, &dw, &dh);
    if (dk_menu.open && dk_in(dk_menu.x, dk_menu.y, dk_menu_w(), dk_menu_h())) L = L_MENU;
    else if (dk_in(dx, dy, dw, dh)) L = L_DOCK;
    else if (dk_my < DK_BAR_H) L = L_BAR;
    else if (dk_drawer) L = L_DRAWER;
    else {
        for (int i = dk_zn - 1; i >= 0; i--) {
            int a = dk_z[i]; if (dk_win[a].min) continue;
            int x, y, w, h; dk_wrect(a, &x, &y, &w, &h);
            if (dk_in(x, y, w, h)) { hitwin = a; L = L_WIN; break; }
        }
    }
    /* 메뉴 */
    if (dk_menu.open) {
        if (L == L_MENU && dk_click) { int k = dk_menu_hit(); if (k >= 0) { dk_menu_owner = dk_menu.owner; dk_menu_pick = dk_menu.id[k]; dk_menu.open = 0; } dk_click = 0; }
        else if (dk_click || dk_rclick || dk_key_esc()) { dk_menu.open = 0; dk_click = 0; dk_rclick = 0; }
    }
    if (L == L_WIN && (dk_click || dk_rclick)) dk_focus(hitwin);
    /* 시스템 메뉴 결과 */
    if (dk_menu_owner == -3) {
        if (dk_menu_pick == 1) { set_page = 3; dk_open(APP_SETTINGS); }
        if (dk_menu_pick == 2) dk_open(APP_SETTINGS);
        if (dk_menu_pick == 3) dk_open(APP_TASK);
        if (dk_menu_pick == 4) g_rt->ResetSystem(0, 0, 0, 0);
        if (dk_menu_pick == 5) g_rt->ResetSystem(2, 0, 0, 0);
    }
    if (dk_menu_owner == -4) {
        if (dk_menu_pick >= 100) { dk_drawer = 0; dk_open(dk_menu_pick - 100); }
        if (dk_menu_pick == 1) for (int i = 0; i < dk_app_count; i++) if (dk_win[i].used) dk_win[i].min = 1;
        if (dk_menu_pick == 2) for (int i = 0; i < dk_app_count; i++) dk_close(i);
    }
    if (dk_menu_owner == -2) {
        if (dk_menu_pick == 1) { set_page = 0; dk_open(APP_SETTINGS); }
        if (dk_menu_pick == 2) dk_open(APP_TERM);
        if (dk_menu_pick == 3) dk_open(APP_FILES);
        if (dk_menu_pick == 4) { set_page = 3; dk_open(APP_SETTINGS); }
    }
    if (dk_menu_owner == -5) {
        if (dk_menu_pick >= 3000) dk_open(dk_menu_pick - 3000);
        else if (dk_menu_pick >= 2000) dk_close(dk_menu_pick - 2000);
        else if (dk_menu_pick >= 1000) dk_toggle_pin(dk_menu_pick - 1000);
    }
    /* 키보드 */
    if (dk_key_esc() && dk_drawer) { dk_drawer = 0; AluKeyboardScanCode = 0; }
    int top = dk_top();
    if (!dk_drawer && top < 0 && AluKeyboardChar > 32 && AluKeyboardChar < 127) { dk_drawer = 1; dk_q[0] = 0; }   /* 바탕화면에서 바로 입력 → 검색 */
    dk_kfocus = dk_drawer ? -100 : top;

    /* 그리기 */
    dk_blit_wall();
    dk_inp = (L == L_DESK); dk_desktop();
    {
        int zc[DK_MAX_APPS], zn = dk_zn; for (int i = 0; i < zn; i++) zc[i] = dk_z[i];
        for (int i = 0; i < zn; i++) {
            int a = zc[i]; if (!dk_win[a].used || dk_win[a].min) continue;
            dk_inp = (L == L_WIN && a == hitwin);
            dk_draw_window(a, dk_kfocus == a);
        }
    }
    if (dk_drawer) { dk_inp = (L == L_DRAWER); dk_drawer_draw(dk_kfocus == -100); }
    dk_inp = (L == L_BAR); dk_topbar();
    dk_inp = (L == L_DOCK); dk_dock();
    if (dk_menu.open) dk_menu_fix();
    dk_inp = (L == L_MENU); dk_menu_draw();
    dk_toast_draw();
    dk_inp = (L == L_DOCK); dk_tooltip();
    dk_inp = 0;
}

#endif /* ALU_DESK_H */
