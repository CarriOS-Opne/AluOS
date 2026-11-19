/*  AluHTML.h  -  AluOS 용 HTML5 / CSS 엔진 (1단계: 파싱 + 스타일 + 레이아웃 + 렌더링)

    사용법 (AluOS.h 다음에 include):
        #define ALUOS_IMPLEMENTATION
        #include "AluOS.h"
        #define ALUHTML_IMPLEMENTATION
        #include "AluHTML.h"

        OS_LOOP()
            ...
            Alu_HTMLViewer(120, 80, 900, 600);   // 파일관리자에서 .html 을 클릭하면 열림
        OS_RENDER()

    직접 쓰고 싶으면:
        AluDoc* d = AluHTML_LoadFile("\\apps\\hello\\index.html");
        AluHTML_Render(d, x, y, w, h, 1);        // 매 프레임 호출

    지원 범위
      HTML : HTML5 문법 (닫는 태그 생략, 속성 따옴표 생략, 엔티티 &amp; &#123; 등), 시맨틱 태그 전부
      CSS  : <style>, <link rel=stylesheet>, style="" / 태그·.class·#id·*·[attr=v]·자손·>·:hover·:first-child
             display(block/inline/inline-block/flex/inline-flex/none/list-item/table 계열)
             position(relative/absolute/fixed), top/right/bottom/left
             width/height/min/max(px, %, em, rem, vw, vh), box-sizing
             margin(auto 가운데 정렬 포함)/padding/border/border-radius
             color/background/opacity, font-size/font-weight/text-align/text-decoration/line-height/white-space
             flex-direction/flex-wrap/justify-content/align-items/align-self/gap/flex/flex-grow/flex-shrink/flex-basis
             overflow(hidden/scroll/auto, 휠 스크롤)
      이미지: BMP (24/32bit)
      아직 : 자바스크립트(2단계), 입력창 편집(3단계), grid, float, transform, 애니메이션
*/
#ifndef ALUHTML_H
#define ALUHTML_H

#ifndef ALUOS_H
#error "AluHTML.h 는 AluOS.h 다음에 include 하세요"
#endif

typedef struct AluDoc AluDoc;

AluDoc*     AluHTML_LoadString(const char* html, const char* base_dir);
AluDoc*     AluHTML_LoadFile(const char* path);
void        AluHTML_Free(AluDoc* d);
int         AluHTML_Render(AluDoc* d, int x, int y, int w, int h, int interactive);  // 리턴: 문서 전체 높이
const char* AluHTML_Title(AluDoc* d);
int         AluHTML_TakeLink(AluDoc* d, char* out, int max);   // 링크가 클릭됐으면 1 + 경로
int         AluHTML_TakeScrollTo(AluDoc* d);                   // #id 링크 → 스크롤할 y (-1 없음)
int         AluHTML_WantsWheel(AluDoc* d);                     // 마우스 아래에 스크롤 영역이 있는지
void        Alu_HTMLViewer(int x, int y, int w, int h);

#ifdef ALUHTML_IMPLEMENTATION

/* ════════════════════════════ 메모리 ════════════════════════════ */
typedef struct AhChunk { struct AhChunk* next; int used, cap; } AhChunk;

static void* ah_alloc(AhChunk** a, int n) {
    n = (n + 7) & ~7;
    if (!*a || (*a)->used + n > (*a)->cap) {
        int cap = n > 65536 ? n : 65536;
        AhChunk* c = (AhChunk*)efi_malloc((unsigned long long)(sizeof(AhChunk) + (unsigned long long)cap));
        if (!c) return 0;
        c->next = *a; c->used = 0; c->cap = cap; *a = c;
    }
    char* p = (char*)(*a + 1) + (*a)->used;
    (*a)->used += n;
    memset(p, 0, (unsigned long long)n);
    return p;
}
static void ah_arena_free(AhChunk** a) { AhChunk* c = *a; while (c) { AhChunk* nx = c->next; efi_free(c); c = nx; } *a = 0; }

/* ════════════════════════════ 문자열 ════════════════════════════ */
static int ah_lc(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
static int ah_sp(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f'; }
static int ah_dig(int c) { return c >= '0' && c <= '9'; }
static int ah_alpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static int ah_ident(int c) { return ah_alpha(c) || ah_dig(c) || c == '-' || c == '_' || c >= 0x80; }
static int ah_len(const char* s) { return (int)efi_strlen(s); }
static int ah_eq(const char* a, const char* b) { if (!a || !b) return 0; while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int ah_eqn(const char* a, int n, const char* b) { for (int i = 0; i < n; i++) if (!b[i] || a[i] != b[i]) return 0; return b[n] == 0; }
static int ah_ieqn(const char* a, int n, const char* b) { for (int i = 0; i < n; i++) if (!b[i] || ah_lc((u8)a[i]) != ah_lc((u8)b[i])) return 0; return b[n] == 0; }
static int ah_ieq(const char* a, const char* b) { return ah_ieqn(a, ah_len(a), b); }
static int ah_iprefix(const char* s, const char* p) { while (*p) { if (ah_lc((u8)*s) != ah_lc((u8)*p)) return 0; s++; p++; } return 1; }
static char* ah_dup(AhChunk** a, const char* s, int n) { char* r = (char*)ah_alloc(a, n + 1); if (r) { memcpy(r, s, (unsigned long long)n); r[n] = 0; } return r; }
static void ah_cpy(char* d, const char* s, int max) { int i = 0; while (s && s[i] && i < max - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static void ah_cat(char* d, const char* s, int max) { int l = ah_len(d); while (s && *s && l < max - 1) d[l++] = *s++; d[l] = 0; }
static int ah_in(const char* t, const char* const* list) { for (; *list; list++) if (ah_eq(t, *list)) return 1; return 0; }
static int ah_blank(const char* s) { while (s && *s) { if (!ah_sp((u8)*s)) return 0; s++; } return 1; }
static int ah_put_utf8(char* o, u32 c) {
    if (c < 0x80) { o[0] = (char)c; return 1; }
    if (c < 0x800) { o[0] = (char)(0xC0 | (c >> 6)); o[1] = (char)(0x80 | (c & 0x3F)); return 2; }
    if (c < 0x10000) { o[0] = (char)(0xE0 | (c >> 12)); o[1] = (char)(0x80 | ((c >> 6) & 0x3F)); o[2] = (char)(0x80 | (c & 0x3F)); return 3; }
    o[0] = (char)(0xF0 | (c >> 18)); o[1] = (char)(0x80 | ((c >> 12) & 0x3F)); o[2] = (char)(0x80 | ((c >> 6) & 0x3F)); o[3] = (char)(0x80 | (c & 0x3F)); return 4;
}
static int ah_isqrt(int v) { if (v <= 0) return 0; int x = v, y = (x + 1) / 2; while (y < x) { x = y; y = (x + v / x) / 2; } return x; }

static const struct { const char* n; u32 c; } ah_ents[] = {
    {"amp",'&'},{"lt",'<'},{"gt",'>'},{"quot",'"'},{"apos",'\''},{"nbsp",0xA0},{"copy",0xA9},{"reg",0xAE},
    {"trade",0x2122},{"hellip",0x2026},{"mdash",0x2014},{"ndash",0x2013},{"laquo",0xAB},{"raquo",0xBB},
    {"middot",0xB7},{"bull",0x2022},{"times",0xD7},{"divide",0xF7},{"deg",0xB0},{"euro",0x20AC},{"yen",0xA5},
    {"pound",0xA3},{"cent",0xA2},{"sect",0xA7},{"para",0xB6},{"larr",0x2190},{"rarr",0x2192},{"uarr",0x2191},
    {"darr",0x2193},{"hearts",0x2665},{"lsquo",0x2018},{"rsquo",0x2019},{"ldquo",0x201C},{"rdquo",0x201D},
    {"check",0x2713},{"plusmn",0xB1},{"frac12",0xBD},{"sup2",0xB2},{0,0}
};
static char* ah_decode(AhChunk** a, const char* s, int n) {
    char* o = (char*)ah_alloc(a, n + 8); int k = 0;
    for (int i = 0; i < n;) {
        if (s[i] == '&') {
            int j = i + 1; u32 c = 0; int ok = 0;
            if (j < n && s[j] == '#') {
                j++; int hex = 0; if (j < n && (s[j] | 32) == 'x') { hex = 1; j++; }
                int st = j;
                while (j < n) {
                    int ch = (u8)s[j], v;
                    if (ah_dig(ch)) v = ch - '0';
                    else if (hex && (ch | 32) >= 'a' && (ch | 32) <= 'f') v = (ch | 32) - 'a' + 10;
                    else break;
                    c = c * (hex ? 16 : 10) + (u32)v; if (c > 0x10FFFF) c = 0xFFFD; j++;
                }
                if (j > st) { ok = 1; if (j < n && s[j] == ';') j++; }
            } else {
                int st = j; while (j < n && j - st < 10 && (ah_alpha((u8)s[j]) || ah_dig((u8)s[j]))) j++;
                for (int e = 0; ah_ents[e].n; e++) if (ah_eqn(s + st, j - st, ah_ents[e].n)) { ok = 1; c = ah_ents[e].c; break; }
                if (ok && j < n && s[j] == ';') j++;
            }
            if (ok && c) { k += ah_put_utf8(o + k, c); i = j; continue; }
        }
        o[k++] = s[i++];
    }
    o[k] = 0; return o;
}

/* ════════════════════════════ 자료구조 ════════════════════════════ */
#define AH_ELEM 1
#define AH_TEXT 2

enum { D_NONE = 0, D_BLOCK, D_INLINE, D_IBLOCK, D_FLEX, D_LIST, D_TABLE, D_ROW, D_CELL, D_IFLEX };

typedef struct AhAttr { char* name; char* val; struct AhAttr* next; } AhAttr;
typedef struct { int v; int u; } AhLen;          /* u: 0 auto/none, 1 px, 2 percent (v = %*100) */

typedef struct {
    int display, position, visibility, opacity;
    u32 color, bg;
    int fs, bold, italic, deco, ws, lh, align, list;
    AhLen w, h, minw, maxw, minh, maxh;
    AhLen m[4], inset[4];                      /* top right bottom left */
    int pad[4], bw[4], bstyle[4], bcset; u32 bc[4];
    int radius, boxsz;
    int fdir, fwrap, justify, aitems, aself, gap, grow, shrink; AhLen basis;
    int overflow;
} AhStyle;

typedef struct AhFrag { struct AhNode* node; struct AhNode* link; const char* s; int len, x, y, w, h, space; } AhFrag;
typedef struct AhImg { char path[256]; int w, h; u32* px; struct AhImg* next; } AhImg;

typedef struct AhNode {
    int type; char* tag; char* text; AhAttr* attrs; char* id; char* cls;
    struct AhNode *parent, *first, *last, *next, *prev;
    AhStyle st;
    int bx, by, bw, bh, rx, ry, m[4];
    AhFrag* frags; int nfrags, cfrags;
    int scroll, scroll_h, abs_pass;
    AhImg* img; int img_done;
} AhNode;

typedef struct AhSimple { char* tag; char* id; char* cls[4]; int ncls; int pseudo; int comb; char* an; char* av; } AhSimple;
typedef struct AhSel { AhSimple* parts; int n; int spec; } AhSel;
typedef struct AhDecl { int prop; char* val; int imp; } AhDecl;
typedef struct AhRule { AhSel sel; AhDecl* decls; int nd; int order; struct AhRule* next; } AhRule;

struct AluDoc {
    AhChunk *mem, *lmem;
    AhNode* root;
    AhRule *rules, *rules_tail; int nrules, uses_hover;
    char base[256], title[128];
    int vw, vh, root_fs, content_h, dirty, ox, oy, prev_down;
    AhNode *hover, *focus;
    char link[256]; int has_link, scroll_to;
    AhNode** absq; int nabs, cabs, pass;
    AhImg* imgs;
};

static void ah_queue_abs(AluDoc* d, AhNode* n);

/* ════════════════════════════ HTML 파서 ════════════════════════════ */
static AhNode* ah_new(AluDoc* d, int type) { AhNode* n = (AhNode*)ah_alloc(&d->mem, (int)sizeof(AhNode)); n->type = type; return n; }
static void ah_append(AhNode* p, AhNode* c) { c->parent = p; c->prev = p->last; if (p->last) p->last->next = c; else p->first = c; p->last = c; }
static const char* ah_attr(AhNode* n, const char* name) { for (AhAttr* a = n->attrs; a; a = a->next) if (ah_eq(a->name, name)) return a->val; return 0; }

static const char* const ah_void[] = {"area","base","br","col","embed","hr","img","input","link","meta","source","track","wbr","param",0};
static const char* const ah_raw[] = {"script","style","textarea","title","xmp",0};
static const char* const ah_pclose[] = {"address","article","aside","blockquote","details","div","dl","fieldset","figcaption","figure",
    "footer","form","h1","h2","h3","h4","h5","h6","header","hr","main","nav","ol","p","pre","section","table","ul","menu",0};

static int ah_find_open(AhNode** st, int sp, const char* tag, const char* const* stop) {
    for (int i = sp - 1; i > 0; i--) {
        if (ah_eq(st[i]->tag, tag)) return i;
        if (stop && ah_in(st[i]->tag, stop)) return -1;
    }
    return -1;
}

static void ah_parse(AluDoc* d, const char* h) {
    static const char* const scope[]   = {"html","body","td","th","table","button",0};
    static const char* const li_stop[] = {"ul","ol","menu","body","html","td","th",0};
    static const char* const dd_stop[] = {"dl","body","html",0};
    static const char* const tr_stop[] = {"table","body","html",0};
    static const char* const td_stop[] = {"tr","table","body","html",0};
    AhNode* st[256]; int sp = 0;
    AhNode* root = ah_new(d, AH_ELEM); root->tag = "#document"; d->root = root; st[sp++] = root;
    const char* p = h;
    if ((u8)p[0] == 0xEF && (u8)p[1] == 0xBB && (u8)p[2] == 0xBF) p += 3;

    while (*p) {
        if (*p == '<') {
            if (p[1] == '!') {
                if (p[2] == '-' && p[3] == '-') { const char* e = p + 4; while (*e && !(e[0] == '-' && e[1] == '-' && e[2] == '>')) e++; p = *e ? e + 3 : e; }
                else { while (*p && *p != '>') p++; if (*p) p++; }
                continue;
            }
            if (p[1] == '?') { while (*p && *p != '>') p++; if (*p) p++; continue; }
            if (p[1] == '/' && ah_alpha((u8)p[2])) {
                char tag[32]; int tl = 0; p += 2;
                while (*p && !ah_sp((u8)*p) && *p != '>' && *p != '/') { if (tl < 31) tag[tl++] = (char)ah_lc((u8)*p); p++; }
                tag[tl] = 0;
                while (*p && *p != '>') p++;
                if (*p) p++;
                for (int i = sp - 1; i > 0; i--) if (ah_eq(st[i]->tag, tag)) { sp = i; break; }
                continue;
            }
            if (ah_alpha((u8)p[1])) {
                char tag[32]; int tl = 0; p++;
                while (*p && !ah_sp((u8)*p) && *p != '>' && *p != '/') { if (tl < 31) tag[tl++] = (char)ah_lc((u8)*p); p++; }
                tag[tl] = 0;
                AhNode* n = ah_new(d, AH_ELEM); n->tag = ah_dup(&d->mem, tag, tl);
                int selfc = 0; AhAttr* lastA = 0;
                for (;;) {
                    while (ah_sp((u8)*p)) p++;
                    if (!*p) break;
                    if (*p == '>') { p++; break; }
                    if (*p == '/') { selfc = 1; p++; continue; }
                    selfc = 0;
                    const char* an = p;
                    while (*p && !ah_sp((u8)*p) && *p != '=' && *p != '>' && !(*p == '/' && p[1] == '>')) p++;
                    int anl = (int)(p - an);
                    if (anl == 0) { p++; continue; }
                    while (ah_sp((u8)*p)) p++;
                    const char* av = ""; int avl = 0;
                    if (*p == '=') {
                        p++; while (ah_sp((u8)*p)) p++;
                        if (*p == '"' || *p == '\'') { char q = *p++; av = p; while (*p && *p != q) p++; avl = (int)(p - av); if (*p) p++; }
                        else { av = p; while (*p && !ah_sp((u8)*p) && *p != '>') p++; avl = (int)(p - av); }
                    }
                    AhAttr* a = (AhAttr*)ah_alloc(&d->mem, (int)sizeof(AhAttr));
                    a->name = ah_dup(&d->mem, an, anl); for (int i = 0; a->name[i]; i++) a->name[i] = (char)ah_lc((u8)a->name[i]);
                    a->val = ah_decode(&d->mem, av, avl);
                    if (lastA) lastA->next = a; else n->attrs = a;
                    lastA = a;
                }
                /* 암묵적으로 닫히는 태그들 */
                if (ah_in(tag, ah_pclose)) { int i = ah_find_open(st, sp, "p", scope); if (i > 0) sp = i; }
                if (ah_eq(tag, "li")) { int i = ah_find_open(st, sp, "li", li_stop); if (i > 0) sp = i; }
                if (ah_eq(tag, "dt") || ah_eq(tag, "dd")) {
                    int i = ah_find_open(st, sp, "dt", dd_stop); if (i > 0) sp = i;
                    i = ah_find_open(st, sp, "dd", dd_stop); if (i > 0) sp = i;
                }
                if (ah_eq(tag, "option") && sp > 1 && ah_eq(st[sp - 1]->tag, "option")) sp--;
                if (ah_eq(tag, "tr")) { int i = ah_find_open(st, sp, "tr", tr_stop); if (i > 0) sp = i; }
                if (ah_eq(tag, "td") || ah_eq(tag, "th")) {
                    int i = ah_find_open(st, sp, "td", td_stop); if (i > 0) sp = i;
                    i = ah_find_open(st, sp, "th", td_stop); if (i > 0) sp = i;
                }
                n->id = (char*)ah_attr(n, "id"); n->cls = (char*)ah_attr(n, "class");
                ah_append(st[sp - 1], n);

                if (ah_in(tag, ah_raw) && !selfc) {
                    const char* s = p;
                    while (*p) {
                        if (p[0] == '<' && p[1] == '/' && ah_iprefix(p + 2, tag) && !ah_ident((u8)p[2 + tl])) break;
                        p++;
                    }
                    int n2 = (int)(p - s);
                    if (n2 > 0) {
                        AhNode* t = ah_new(d, AH_TEXT);
                        t->text = (ah_eq(tag, "script") || ah_eq(tag, "style")) ? ah_dup(&d->mem, s, n2) : ah_decode(&d->mem, s, n2);
                        ah_append(n, t);
                    }
                    if (*p) { while (*p && *p != '>') p++; if (*p) p++; }
                    continue;
                }
                if (!ah_in(tag, ah_void) && !selfc && sp < 255) st[sp++] = n;
                continue;
            }
        }
        const char* s = p; p++;
        while (*p && *p != '<') p++;
        AhNode* t = ah_new(d, AH_TEXT);
        t->text = ah_decode(&d->mem, s, (int)(p - s));
        ah_append(st[sp - 1], t);
    }
}

/* ════════════════════════════ CSS 파서 ════════════════════════════ */
enum { P_DISPLAY, P_POSITION, P_VISIBILITY, P_OPACITY, P_COLOR, P_BG, P_BGC, P_FS, P_FW, P_FSTYLE, P_FONT, P_DECO, P_WS, P_LH, P_ALIGN, P_LIST, P_LISTT,
       P_W, P_H, P_MINW, P_MAXW, P_MINH, P_MAXH,
       P_M, P_MT, P_MR, P_MB, P_ML, P_P, P_PT, P_PR, P_PB, P_PL,
       P_B, P_BT, P_BR, P_BB, P_BL, P_BW, P_BC, P_BS, P_RAD,
       P_TOP, P_RIGHT, P_BOTTOM, P_LEFT, P_INSET,
       P_FDIR, P_FWRAP, P_FFLOW, P_JUST, P_AITEMS, P_ASELF, P_GAP, P_FLEX, P_GROW, P_SHRINK, P_BASIS,
       P_OVER, P_BOXSZ, P_COUNT };
static const char* const ah_props[] = {
    "display","position","visibility","opacity","color","background","background-color","font-size","font-weight","font-style","font",
    "text-decoration","white-space","line-height","text-align","list-style","list-style-type",
    "width","height","min-width","max-width","min-height","max-height",
    "margin","margin-top","margin-right","margin-bottom","margin-left","padding","padding-top","padding-right","padding-bottom","padding-left",
    "border","border-top","border-right","border-bottom","border-left","border-width","border-color","border-style","border-radius",
    "top","right","bottom","left","inset",
    "flex-direction","flex-wrap","flex-flow","justify-content","align-items","align-self","gap","flex","flex-grow","flex-shrink","flex-basis",
    "overflow","box-sizing",0
};
static int ah_prop_id(const char* s, int n) {
    for (int i = 0; ah_props[i]; i++) if (ah_ieqn(s, n, ah_props[i])) return i;
    if (ah_ieqn(s, n, "text-decoration-line")) return P_DECO;
    if (ah_ieqn(s, n, "row-gap") || ah_ieqn(s, n, "column-gap")) return P_GAP;
    if (ah_ieqn(s, n, "overflow-y")) return P_OVER;
    return -1;
}

static int ah_parse_decls(AhChunk** a, const char* s, int n, AhDecl* out, int max) {
    int k = 0, i = 0;
    while (i < n && k < max) {
        while (i < n && (ah_sp((u8)s[i]) || s[i] == ';')) i++;
        if (i >= n) break;
        int ps = i; while (i < n && s[i] != ':' && s[i] != ';') i++;
        int pe = i; while (pe > ps && ah_sp((u8)s[pe - 1])) pe--;
        if (i >= n || s[i] != ':') continue;
        i++;
        int vs = i, paren = 0;
        while (i < n && (s[i] != ';' || paren)) { if (s[i] == '(') paren++; else if (s[i] == ')' && paren) paren--; i++; }
        int ve = i;
        while (vs < ve && ah_sp((u8)s[vs])) vs++;
        while (ve > vs && ah_sp((u8)s[ve - 1])) ve--;
        int imp = 0;
        for (int q = ve - 1; q >= vs; q--) if (s[q] == '!') { if (ah_ieqn(s + q + 1, ve - q - 1, "important")) { imp = 1; ve = q; while (ve > vs && ah_sp((u8)s[ve - 1])) ve--; } break; }
        int id = ah_prop_id(s + ps, pe - ps);
        if (id < 0 || ve <= vs) continue;
        out[k].prop = id; out[k].val = ah_dup(a, s + vs, ve - vs); out[k].imp = imp; k++;
    }
    return k;
}

static int ah_read_ident(const char* s, int n, int i, int* e) { int j = i; while (j < n && ah_ident((u8)s[j])) j++; *e = j; return j - i; }

static int ah_parse_sel(AhChunk** a, const char* s, int n, AhSel* out) {
    AhSimple parts[12]; int np = 0, comb = 0, i = 0, spec = 0;
    while (i < n) {
        if (ah_sp((u8)s[i])) { if (np > 0 && comb == 0) comb = 1; i++; continue; }
        if (s[i] == '>') { comb = 2; i++; continue; }
        if (s[i] == '+' || s[i] == '~') return 0;
        if (np >= 12) return 0;
        AhSimple* c = &parts[np]; memset(c, 0, sizeof(*c));
        c->comb = np ? (comb ? comb : 1) : 0;
        int any = 0, e, l;
        for (;;) {
            if (i >= n) break;
            char ch = s[i];
            if (ch == '*') { i++; any = 1; continue; }
            if (ch == '.') { l = ah_read_ident(s, n, i + 1, &e); if (!l) return 0; if (c->ncls < 4) c->cls[c->ncls++] = ah_dup(a, s + i + 1, l); i = e; spec += 100; any = 1; continue; }
            if (ch == '#') { l = ah_read_ident(s, n, i + 1, &e); if (!l) return 0; c->id = ah_dup(a, s + i + 1, l); i = e; spec += 10000; any = 1; continue; }
            if (ch == ':') {
                if (i + 1 < n && s[i + 1] == ':') return 0;
                l = ah_read_ident(s, n, i + 1, &e); const char* ps = s + i + 1;
                if (ah_ieqn(ps, l, "hover")) c->pseudo |= 1;
                else if (ah_ieqn(ps, l, "focus")) c->pseudo |= 2;
                else if (ah_ieqn(ps, l, "active")) c->pseudo |= 4;
                else if (ah_ieqn(ps, l, "first-child")) c->pseudo |= 8;
                else if (ah_ieqn(ps, l, "last-child")) c->pseudo |= 16;
                else if (ah_ieqn(ps, l, "link") || ah_ieqn(ps, l, "visited") || ah_ieqn(ps, l, "root")) { }
                else return 0;
                i = e; spec += 100; any = 1; continue;
            }
            if (ch == '[') {
                int j = i + 1; while (j < n && ah_sp((u8)s[j])) j++;
                l = ah_read_ident(s, n, j, &e); if (!l) return 0;
                c->an = ah_dup(a, s + j, l); for (int q = 0; c->an[q]; q++) c->an[q] = (char)ah_lc((u8)c->an[q]);
                j = e; while (j < n && ah_sp((u8)s[j])) j++;
                if (j < n && s[j] == '=') {
                    j++; while (j < n && ah_sp((u8)s[j])) j++;
                    int vs, ve;
                    if (j < n && (s[j] == '"' || s[j] == '\'')) { char q = s[j++]; vs = j; while (j < n && s[j] != q) j++; ve = j; if (j < n) j++; }
                    else { vs = j; while (j < n && s[j] != ']' && !ah_sp((u8)s[j])) j++; ve = j; }
                    c->av = ah_dup(a, s + vs, ve - vs);
                } else if (j < n && s[j] != ']') return 0;
                while (j < n && s[j] != ']') j++;
                i = j + 1; spec += 100; any = 1; continue;
            }
            if (ah_ident((u8)ch) && !c->tag) {
                l = ah_read_ident(s, n, i, &e);
                c->tag = ah_dup(a, s + i, l); for (int q = 0; c->tag[q]; q++) c->tag[q] = (char)ah_lc((u8)c->tag[q]);
                i = e; spec += 1; any = 1; continue;
            }
            break;
        }
        if (!any) return 0;
        np++; comb = 0;
    }
    if (!np) return 0;
    out->parts = (AhSimple*)ah_alloc(a, (int)sizeof(AhSimple) * np);
    memcpy(out->parts, parts, sizeof(AhSimple) * (unsigned long long)np);
    out->n = np; out->spec = spec;
    return 1;
}

static void ah_css(AluDoc* d, const char* css) {
    int n = ah_len(css);
    char* b = (char*)ah_alloc(&d->mem, n + 1); int k = 0;
    for (int i = 0; i < n;) {
        if (css[i] == '/' && i + 1 < n && css[i + 1] == '*') { i += 2; while (i < n && !(css[i] == '*' && i + 1 < n && css[i + 1] == '/')) i++; i += 2; continue; }
        b[k++] = css[i++];
    }
    b[k] = 0; n = k;
    int i = 0;
    while (i < n) {
        while (i < n && ah_sp((u8)b[i])) i++;
        if (i >= n) break;
        if (b[i] == '@') {
            int j = i; while (j < n && b[j] != '{' && b[j] != ';') j++;
            if (j < n && b[j] == ';') { i = j + 1; continue; }
            int depth = 0;
            while (j < n) { if (b[j] == '{') depth++; else if (b[j] == '}') { depth--; if (depth == 0) { j++; break; } } j++; }
            i = j; continue;
        }
        int ss = i; while (i < n && b[i] != '{') i++;
        if (i >= n) break;
        int se = i; i++;
        int ds = i; while (i < n && b[i] != '}') i++;
        int de = i; if (i < n) i++;
        AhDecl tmp[64]; int nd = ah_parse_decls(&d->mem, b + ds, de - ds, tmp, 64);
        if (!nd) continue;
        AhDecl* decls = (AhDecl*)ah_alloc(&d->mem, (int)sizeof(AhDecl) * nd);
        memcpy(decls, tmp, sizeof(AhDecl) * (unsigned long long)nd);
        int q = ss;
        while (q < se) {
            int e = q; while (e < se && b[e] != ',') e++;
            AhSel sel;
            if (ah_parse_sel(&d->mem, b + q, e - q, &sel)) {
                AhRule* r = (AhRule*)ah_alloc(&d->mem, (int)sizeof(AhRule));
                r->sel = sel; r->decls = decls; r->nd = nd; r->order = d->nrules++;
                if (d->rules_tail) d->rules_tail->next = r; else d->rules = r;
                d->rules_tail = r;
                for (int t = 0; t < sel.n; t++) if (sel.parts[t].pseudo & 7) d->uses_hover = 1;
            }
            q = e + 1;
        }
    }
}

/* ════════════════════════════ 선택자 매칭 ════════════════════════════ */
static int ah_has_class(const char* cls, const char* c) {
    if (!cls) return 0;
    int n = ah_len(c); const char* p = cls;
    while (*p) {
        while (ah_sp((u8)*p)) p++;
        const char* s = p; while (*p && !ah_sp((u8)*p)) p++;
        if (p - s == n && ah_eqn(s, n, c)) return 1;
    }
    return 0;
}
static int ah_hovered(AluDoc* d, AhNode* n) { for (AhNode* h = d->hover; h; h = h->parent) if (h == n) return 1; return 0; }
static int ah_mcomp(AluDoc* d, AhNode* n, AhSimple* c) {
    if (n->type != AH_ELEM || n->tag[0] == '#') return 0;
    if (c->tag && !ah_eq(c->tag, n->tag)) return 0;
    if (c->id && !(n->id && ah_eq(c->id, n->id))) return 0;
    for (int i = 0; i < c->ncls; i++) if (!ah_has_class(n->cls, c->cls[i])) return 0;
    if (c->an) { const char* v = ah_attr(n, c->an); if (!v) return 0; if (c->av && !ah_ieq(v, c->av)) return 0; }
    if (c->pseudo) {
        if ((c->pseudo & 1) && !ah_hovered(d, n)) return 0;
        if ((c->pseudo & 2) && d->focus != n) return 0;
        if ((c->pseudo & 4) && !(AluMouseDown && ah_hovered(d, n))) return 0;
        if (c->pseudo & 8) { AhNode* p = n->prev; while (p && p->type != AH_ELEM) p = p->prev; if (p) return 0; }
        if (c->pseudo & 16) { AhNode* p = n->next; while (p && p->type != AH_ELEM) p = p->next; if (p) return 0; }
    }
    return 1;
}
static int ah_match_from(AluDoc* d, AhNode* n, AhSel* s, int i) {
    if (i == 0) return 1;
    if (s->parts[i].comb == 2) {
        AhNode* p = n->parent;
        return p && ah_mcomp(d, p, &s->parts[i - 1]) && ah_match_from(d, p, s, i - 1);
    }
    for (AhNode* p = n->parent; p; p = p->parent)
        if (ah_mcomp(d, p, &s->parts[i - 1]) && ah_match_from(d, p, s, i - 1)) return 1;
    return 0;
}
static int ah_match(AluDoc* d, AhNode* n, AhSel* s) { return ah_mcomp(d, n, &s->parts[s->n - 1]) && ah_match_from(d, n, s, s->n - 1); }

/* ════════════════════════════ 값 해석 ════════════════════════════ */
static int ah_num(const char** pp, int* out100) {
    const char* p = *pp; int neg = 0;
    if (*p == '-') { neg = 1; p++; } else if (*p == '+') p++;
    if (!ah_dig((u8)*p) && !(*p == '.' && ah_dig((u8)p[1]))) return 0;
    int v = 0;
    while (ah_dig((u8)*p)) { v = v * 10 + (*p - '0'); if (v > 1000000) v = 1000000; p++; }
    v *= 100;
    if (*p == '.') { p++; int f = 10; while (ah_dig((u8)*p)) { v += (*p - '0') * f; f /= 10; p++; } }
    *out100 = neg ? -v : v; *pp = p; return 1;
}
static int ah_tok(const char* v, char out[][64], int max) {
    int n = 0;
    while (*v && n < max) {
        while (ah_sp((u8)*v) || *v == ',') v++;
        if (!*v) break;
        int k = 0, paren = 0;
        while (*v && (paren || (!ah_sp((u8)*v) && *v != ','))) {
            if (*v == '(') paren++; else if (*v == ')' && paren) paren--;
            if (k < 63) out[n][k++] = *v;
            v++;
        }
        out[n][k] = 0; n++;
    }
    return n;
}
static int ah_plen(AluDoc* d, const char* v, int fs, AhLen* L) {
    while (ah_sp((u8)*v)) v++;
    if (ah_ieq(v, "auto") || ah_ieq(v, "none")) { L->u = 0; L->v = 0; return 1; }
    const char* p = v; int x;
    if (!ah_num(&p, &x)) return 0;
    if (*p == '%') { L->u = 2; L->v = x; return 1; }
    L->u = 1;
    if (!*p || ah_ieq(p, "px")) L->v = x / 100;
    else if (ah_ieq(p, "em")) L->v = fs * x / 100;
    else if (ah_ieq(p, "rem")) L->v = d->root_fs * x / 100;
    else if (ah_ieq(p, "vw")) L->v = d->vw * x / 10000;
    else if (ah_ieq(p, "vh")) L->v = d->vh * x / 10000;
    else if (ah_ieq(p, "pt")) L->v = x * 4 / 300;
    else if (ah_ieq(p, "ch")) L->v = fs * x / 200;
    else return 0;
    return 1;
}
static int ah_px(AluDoc* d, const char* v, int fs, int* out) { AhLen L; if (!ah_plen(d, v, fs, &L)) return 0; *out = L.u == 1 ? L.v : 0; return 1; }

static const struct { const char* n; u32 c; } ah_named[] = {
    {"black",0x000000},{"white",0xFFFFFF},{"red",0xFF0000},{"green",0x008000},{"blue",0x0000FF},{"yellow",0xFFFF00},
    {"gray",0x808080},{"grey",0x808080},{"silver",0xC0C0C0},{"maroon",0x800000},{"purple",0x800080},{"fuchsia",0xFF00FF},
    {"magenta",0xFF00FF},{"lime",0x00FF00},{"olive",0x808000},{"navy",0x000080},{"teal",0x008080},{"aqua",0x00FFFF},
    {"cyan",0x00FFFF},{"orange",0xFFA500},{"pink",0xFFC0CB},{"brown",0xA52A2A},{"gold",0xFFD700},{"skyblue",0x87CEEB},
    {"lightblue",0xADD8E6},{"lightgray",0xD3D3D3},{"lightgrey",0xD3D3D3},{"darkgray",0xA9A9A9},{"darkgrey",0xA9A9A9},
    {"dimgray",0x696969},{"coral",0xFF7F50},{"tomato",0xFF6347},{"crimson",0xDC143C},{"indigo",0x4B0082},{"violet",0xEE82EE},
    {"whitesmoke",0xF5F5F5},{"gainsboro",0xDCDCDC},{"dodgerblue",0x1E90FF},{"royalblue",0x4169E1},{"steelblue",0x4682B4},
    {"slategray",0x708090},{"darkblue",0x00008B},{"darkgreen",0x006400},{"darkred",0x8B0000},{"ivory",0xFFFFF0},
    {"beige",0xF5F5DC},{"khaki",0xF0E68C},{"salmon",0xFA8072},{"tan",0xD2B48C},{"lavender",0xE6E6FA},{"orangered",0xFF4500},
    {"limegreen",0x32CD32},{"seagreen",0x2E8B57},{"hotpink",0xFF69B4},{"deepskyblue",0x00BFFF},{"midnightblue",0x191970},
    {"aliceblue",0xF0F8FF},{"ghostwhite",0xF8F8FF},{"snow",0xFFFAFA},{"linen",0xFAF0E6},{"chocolate",0xD2691E},
    {"firebrick",0xB22222},{"darkorange",0xFF8C00},{"turquoise",0x40E0D0},{"plum",0xDDA0DD},{"orchid",0xDA70D6},
    {"lightgreen",0x90EE90},{"darkslategray",0x2F4F4F},{"lightyellow",0xFFFFE0},{"mintcream",0xF5FFFA},{0,0}
};
static int ah_hexd(int c) { if (ah_dig(c)) return c - '0'; c |= 32; if (c >= 'a' && c <= 'f') return c - 'a' + 10; return -1; }
static int ah_pcolor(const char* v, u32 cur, u32* out) {
    while (ah_sp((u8)*v)) v++;
    if (*v == '#') {
        int h[8], n = 0; v++;
        while (n < 8 && ah_hexd((u8)v[n]) >= 0) { h[n] = ah_hexd((u8)v[n]); n++; }
        int r, g, b, a = 255;
        if (n == 3 || n == 4) { r = h[0] * 17; g = h[1] * 17; b = h[2] * 17; if (n == 4) a = h[3] * 17; }
        else if (n == 6 || n == 8) { r = h[0] * 16 + h[1]; g = h[2] * 16 + h[3]; b = h[4] * 16 + h[5]; if (n == 8) a = h[6] * 16 + h[7]; }
        else return 0;
        *out = ((u32)a << 24) | ((u32)r << 16) | ((u32)g << 8) | (u32)b; return 1;
    }
    if (ah_iprefix(v, "rgb") || ah_iprefix(v, "hsl")) {
        if (ah_iprefix(v, "hsl")) { *out = cur; return 1; }
        const char* p = v; while (*p && *p != '(') p++;
        if (!*p) return 0;
        p++;
        int c[4] = {0, 0, 0, 255}, k = 0;
        while (*p && *p != ')' && k < 4) {
            while (ah_sp((u8)*p) || *p == ',' || *p == '/') p++;
            int x; if (!ah_num(&p, &x)) break;
            if (*p == '%') { p++; c[k] = k < 3 ? x * 255 / 10000 : x * 255 / 10000; }
            else c[k] = k < 3 ? x / 100 : x * 255 / 100;
            if (c[k] < 0) c[k] = 0; if (c[k] > 255) c[k] = 255;
            k++;
        }
        if (k < 3) return 0;
        *out = ((u32)c[3] << 24) | ((u32)c[0] << 16) | ((u32)c[1] << 8) | (u32)c[2]; return 1;
    }
    if (ah_ieq(v, "transparent")) { *out = 0; return 1; }
    if (ah_ieq(v, "currentcolor")) { *out = cur; return 1; }
    for (int i = 0; ah_named[i].n; i++) if (ah_ieq(v, ah_named[i].n)) { *out = 0xFF000000 | ah_named[i].c; return 1; }
    return 0;
}

static int ah_kw(const char* v, const char* const* names, const int* vals, int dflt) {
    for (int i = 0; names[i]; i++) if (ah_ieq(v, names[i])) return vals[i];
    return dflt;
}

static void ah_set4len(AluDoc* d, AhLen* dst, const char* v, int fs) {
    char t[4][64]; int n = ah_tok(v, t, 4); AhLen L[4];
    for (int i = 0; i < n; i++) if (!ah_plen(d, t[i], fs, &L[i])) return;
    if (n == 1) { dst[0] = dst[1] = dst[2] = dst[3] = L[0]; }
    else if (n == 2) { dst[0] = dst[2] = L[0]; dst[1] = dst[3] = L[1]; }
    else if (n == 3) { dst[0] = L[0]; dst[1] = dst[3] = L[1]; dst[2] = L[2]; }
    else if (n == 4) { dst[0] = L[0]; dst[1] = L[1]; dst[2] = L[2]; dst[3] = L[3]; }
}
static void ah_set4px(AluDoc* d, int* dst, const char* v, int fs) {
    AhLen L[4]; for (int i = 0; i < 4; i++) { L[i].u = 1; L[i].v = dst[i]; }
    ah_set4len(d, L, v, fs);
    for (int i = 0; i < 4; i++) dst[i] = L[i].u == 1 ? L[i].v : 0;
}
static int ah_bwidth(AluDoc* d, const char* t, int fs, int* out) {
    if (ah_ieq(t, "thin")) { *out = 1; return 1; }
    if (ah_ieq(t, "medium")) { *out = 3; return 1; }
    if (ah_ieq(t, "thick")) { *out = 5; return 1; }
    return ah_px(d, t, fs, out);
}
static int ah_bstyle(const char* t) {
    if (ah_ieq(t, "none") || ah_ieq(t, "hidden")) return 0;
    if (ah_ieq(t, "solid") || ah_ieq(t, "dashed") || ah_ieq(t, "dotted") || ah_ieq(t, "double") || ah_ieq(t, "groove") ||
        ah_ieq(t, "ridge") || ah_ieq(t, "inset") || ah_ieq(t, "outset")) return 1;
    return -1;
}
static void ah_border(AluDoc* d, AhStyle* s, int side, const char* v) {
    char t[4][64]; int n = ah_tok(v, t, 4);
    int w = -2, st = -1; u32 c = 0; int hasc = 0;
    for (int i = 0; i < n; i++) {
        int bs = ah_bstyle(t[i]); if (bs >= 0) { st = bs; continue; }
        int x; if (ah_bwidth(d, t[i], s->fs, &x)) { w = x; continue; }
        u32 cc; if (ah_pcolor(t[i], s->color, &cc)) { c = cc; hasc = 1; }
    }
    for (int i = 0; i < 4; i++) {
        if (side >= 0 && side != i) continue;
        s->bstyle[i] = st < 0 ? (n ? 1 : 0) : st;
        s->bw[i] = w == -2 ? -1 : w;
        if (hasc) { s->bc[i] = c; s->bcset |= 1 << i; } else s->bcset &= ~(1 << i);
    }
}

static void ah_apply(AluDoc* d, AhStyle* s, AhStyle* p, int prop, const char* v) {
    char t[4][64]; int n, x; u32 c;
    if (ah_ieq(v, "inherit")) {
        if (!p) return;
        if (prop == P_COLOR) s->color = p->color; else if (prop == P_BG || prop == P_BGC) s->bg = p->bg;
        else if (prop == P_FS) s->fs = p->fs; else if (prop == P_ALIGN) s->align = p->align;
        return;
    }
    if (ah_ieq(v, "initial") || ah_ieq(v, "unset")) return;
    switch (prop) {
    case P_DISPLAY: {
        static const char* const nm[] = {"none","block","inline","inline-block","flex","list-item","table","table-row","table-cell","inline-flex",
            "grid","inline-grid","table-row-group","table-header-group","table-footer-group","contents","flow-root",0};
        static const int vl[] = {D_NONE,D_BLOCK,D_INLINE,D_IBLOCK,D_FLEX,D_LIST,D_TABLE,D_ROW,D_CELL,D_IFLEX,
            D_BLOCK,D_IBLOCK,D_BLOCK,D_BLOCK,D_BLOCK,D_INLINE,D_BLOCK};
        s->display = ah_kw(v, nm, vl, s->display); break;
    }
    case P_POSITION: { static const char* const nm[] = {"static","relative","absolute","fixed","sticky",0}; static const int vl[] = {0,1,2,3,1}; s->position = ah_kw(v, nm, vl, s->position); break; }
    case P_VISIBILITY: s->visibility = (ah_ieq(v, "hidden") || ah_ieq(v, "collapse")) ? 1 : 0; break;
    case P_OPACITY: { const char* q = v; if (ah_num(&q, &x)) { if (*q == '%') x /= 100; s->opacity = x * 255 / 100; if (s->opacity < 0) s->opacity = 0; if (s->opacity > 255) s->opacity = 255; } break; }
    case P_COLOR: if (ah_pcolor(v, p ? p->color : 0xFF000000, &c)) s->color = c; break;
    case P_BG: case P_BGC:
        if (ah_ieq(v, "none")) { s->bg = 0; break; }
        n = ah_tok(v, t, 4);
        for (int i = 0; i < n; i++) {
            if (ah_pcolor(t[i], s->color, &c)) { s->bg = c; break; }
            if (ah_iprefix(t[i], "linear-gradient") || ah_iprefix(t[i], "radial-gradient")) {   /* 그라디언트 → 첫 번째 색 */
                char in[64]; const char* q = t[i]; while (*q && *q != '(') q++; if (*q) q++;
                char g[6][64]; int gn = ah_tok(q, g, 6);
                for (int k = 0; k < gn; k++) { int l = ah_len(g[k]); if (l && g[k][l - 1] == ')') g[k][l - 1] = 0; ah_cpy(in, g[k], 64); if (ah_pcolor(in, s->color, &c)) { s->bg = c; break; } }
                break;
            }
        }
        break;
    case P_FS: {
        static const char* const nm[] = {"xx-small","x-small","small","medium","large","x-large","xx-large",0};
        static const int vl[] = {9,10,13,16,18,24,32};
        int pf = p ? p->fs : 16, k = ah_kw(v, nm, vl, -1);
        if (k > 0) { s->fs = k; break; }
        if (ah_ieq(v, "smaller")) { s->fs = pf * 83 / 100; break; }
        if (ah_ieq(v, "larger")) { s->fs = pf * 120 / 100; break; }
        AhLen L; if (ah_plen(d, v, pf, &L)) { if (L.u == 2) s->fs = pf * L.v / 10000; else if (L.u == 1) s->fs = L.v; }
        if (s->fs < 4) s->fs = 4; if (s->fs > 400) s->fs = 400;
        break;
    }
    case P_FW: { const char* q = v; if (ah_num(&q, &x)) s->bold = x >= 60000; else s->bold = ah_ieq(v, "bold") || ah_ieq(v, "bolder"); break; }
    case P_FSTYLE: s->italic = ah_ieq(v, "italic") || ah_ieq(v, "oblique"); break;
    case P_FONT:
        n = ah_tok(v, t, 4);
        for (int i = 0; i < n; i++) {
            if (ah_ieq(t[i], "bold")) s->bold = 1;
            else if (ah_ieq(t[i], "italic")) s->italic = 1;
            else if (ah_dig((u8)t[i][0]) || t[i][0] == '.') {
                char* sl = t[i]; while (*sl && *sl != '/') sl++;
                if (*sl) { *sl = 0; ah_apply(d, s, p, P_LH, sl + 1); }
                ah_apply(d, s, p, P_FS, t[i]);
            }
        }
        break;
    case P_DECO: s->deco = 0; if (ah_iprefix(v, "underline") || ah_len(v) > 9) { n = ah_tok(v, t, 4); for (int i = 0; i < n; i++) { if (ah_ieq(t[i], "underline")) s->deco |= 1; if (ah_ieq(t[i], "line-through")) s->deco |= 2; } } else if (ah_ieq(v, "line-through")) s->deco = 2; break;
    case P_WS: { static const char* const nm[] = {"normal","pre","nowrap","pre-wrap","pre-line","break-spaces",0}; static const int vl[] = {0,1,2,3,3,3}; s->ws = ah_kw(v, nm, vl, s->ws); break; }
    case P_LH: {
        if (ah_ieq(v, "normal")) { s->lh = 0; break; }
        const char* q = v; if (!ah_num(&q, &x)) break;
        if (!*q) s->lh = -x;
        else if (*q == '%') s->lh = -(x / 100);
        else { AhLen L; if (ah_plen(d, v, s->fs, &L) && L.u == 1) s->lh = L.v > 0 ? L.v : 1; }
        break;
    }
    case P_ALIGN: { static const char* const nm[] = {"left","start","justify","center","right","end","-webkit-center",0}; static const int vl[] = {0,0,0,1,2,2,1}; s->align = ah_kw(v, nm, vl, s->align); break; }
    case P_LIST: case P_LISTT: {
        static const char* const nm[] = {"none","disc","decimal","circle","square",0}; static const int vl[] = {0,1,2,3,4};
        n = ah_tok(v, t, 4); for (int i = 0; i < n; i++) { int k = ah_kw(t[i], nm, vl, -1); if (k >= 0) s->list = k; }
        break;
    }
    case P_W: ah_plen(d, v, s->fs, &s->w); break;
    case P_H: ah_plen(d, v, s->fs, &s->h); break;
    case P_MINW: ah_plen(d, v, s->fs, &s->minw); break;
    case P_MAXW: ah_plen(d, v, s->fs, &s->maxw); break;
    case P_MINH: ah_plen(d, v, s->fs, &s->minh); break;
    case P_MAXH: ah_plen(d, v, s->fs, &s->maxh); break;
    case P_M: ah_set4len(d, s->m, v, s->fs); break;
    case P_MT: case P_MR: case P_MB: case P_ML: ah_plen(d, v, s->fs, &s->m[prop - P_MT]); break;
    case P_P: ah_set4px(d, s->pad, v, s->fs); break;
    case P_PT: case P_PR: case P_PB: case P_PL: if (ah_px(d, v, s->fs, &x)) s->pad[prop - P_PT] = x < 0 ? 0 : x; break;
    case P_B: ah_border(d, s, -1, v); break;
    case P_BT: case P_BR: case P_BB: case P_BL: ah_border(d, s, prop - P_BT, v); break;
    case P_BW: {
        n = ah_tok(v, t, 4); int w[4];
        for (int i = 0; i < n; i++) if (!ah_bwidth(d, t[i], s->fs, &w[i])) return;
        if (n == 1) w[1] = w[2] = w[3] = w[0]; else if (n == 2) { w[2] = w[0]; w[3] = w[1]; } else if (n == 3) w[3] = w[1];
        if (n) for (int i = 0; i < 4; i++) s->bw[i] = w[i];
        break;
    }
    case P_BC: {
        n = ah_tok(v, t, 4); u32 cc[4];
        for (int i = 0; i < n; i++) if (!ah_pcolor(t[i], s->color, &cc[i])) return;
        if (n == 1) cc[1] = cc[2] = cc[3] = cc[0]; else if (n == 2) { cc[2] = cc[0]; cc[3] = cc[1]; } else if (n == 3) cc[3] = cc[1];
        if (n) for (int i = 0; i < 4; i++) { s->bc[i] = cc[i]; s->bcset |= 1 << i; }
        break;
    }
    case P_BS: {
        n = ah_tok(v, t, 4); int b[4];
        for (int i = 0; i < n; i++) { b[i] = ah_bstyle(t[i]); if (b[i] < 0) return; }
        if (n == 1) b[1] = b[2] = b[3] = b[0]; else if (n == 2) { b[2] = b[0]; b[3] = b[1]; } else if (n == 3) b[3] = b[1];
        if (n) for (int i = 0; i < 4; i++) s->bstyle[i] = b[i];
        break;
    }
    case P_RAD: { n = ah_tok(v, t, 4); AhLen L; if (n && ah_plen(d, t[0], s->fs, &L)) s->radius = L.u == 2 ? -(L.v / 100) : (L.u == 1 ? L.v : 0); break; }
    case P_TOP: case P_RIGHT: case P_BOTTOM: case P_LEFT: ah_plen(d, v, s->fs, &s->inset[prop - P_TOP]); break;
    case P_INSET: ah_set4len(d, s->inset, v, s->fs); break;
    case P_FDIR: s->fdir = ah_iprefix(v, "column") ? 1 : 0; break;
    case P_FWRAP: s->fwrap = ah_ieq(v, "wrap") || ah_ieq(v, "wrap-reverse"); break;
    case P_FFLOW: n = ah_tok(v, t, 4); for (int i = 0; i < n; i++) { if (ah_iprefix(t[i], "column")) s->fdir = 1; else if (ah_iprefix(t[i], "row")) s->fdir = 0; else if (ah_iprefix(t[i], "wrap")) s->fwrap = 1; else if (ah_ieq(t[i], "nowrap")) s->fwrap = 0; } break;
    case P_JUST: {
        static const char* const nm[] = {"flex-start","start","left","normal","center","flex-end","end","right","space-between","space-around","space-evenly",0};
        static const int vl[] = {0,0,0,0,1,2,2,2,3,4,5};
        s->justify = ah_kw(v, nm, vl, s->justify); break;
    }
    case P_AITEMS: case P_ASELF: {
        static const char* const nm[] = {"stretch","normal","flex-start","start","baseline","center","flex-end","end","auto",0};
        static const int vl[] = {0,0,1,1,1,2,3,3,-1};
        int k = ah_kw(v, nm, vl, -2); if (k == -2) break;
        if (prop == P_AITEMS) s->aitems = k < 0 ? 0 : k; else s->aself = k;
        break;
    }
    case P_GAP: n = ah_tok(v, t, 4); if (n && ah_px(d, t[0], s->fs, &x)) s->gap = x; break;
    case P_FLEX:
        if (ah_ieq(v, "none")) { s->grow = 0; s->shrink = 0; s->basis.u = 0; break; }
        if (ah_ieq(v, "auto")) { s->grow = 100; s->shrink = 100; s->basis.u = 0; break; }
        n = ah_tok(v, t, 4);
        { int nums = 0, hasb = 0;
          for (int i = 0; i < n; i++) {
              const char* q = t[i];
              if (ah_num(&q, &x) && !*q) { if (nums == 0) s->grow = x; else s->shrink = x; nums++; }
              else { AhLen L; if (ah_plen(d, t[i], s->fs, &L)) { s->basis = L; hasb = 1; } }
          }
          if (nums == 1) s->shrink = 100;
          if (!hasb && nums) { s->basis.u = 1; s->basis.v = 0; }
        }
        break;
    case P_GROW: { const char* q = v; if (ah_num(&q, &x)) s->grow = x; break; }
    case P_SHRINK: { const char* q = v; if (ah_num(&q, &x)) s->shrink = x; break; }
    case P_BASIS: if (ah_ieq(v, "content")) s->basis.u = 0; else ah_plen(d, v, s->fs, &s->basis); break;
    case P_OVER: { static const char* const nm[] = {"visible","hidden","clip","scroll","auto","overlay",0}; static const int vl[] = {0,1,1,2,2,2}; n = ah_tok(v, t, 2); if (n) s->overflow = ah_kw(t[n - 1], nm, vl, s->overflow); break; }
    case P_BOXSZ: s->boxsz = ah_ieq(v, "border-box"); break;
    }
}

/* ════════════════════════════ 스타일 계산 ════════════════════════════ */
static int ah_replaced(AhNode* n) {
    if (n->type != AH_ELEM) return 0;
    const char* t = n->tag;
    return ah_eq(t, "img") || ah_eq(t, "input") || ah_eq(t, "textarea") || ah_eq(t, "select") || ah_eq(t, "canvas") || ah_eq(t, "video") || ah_eq(t, "iframe");
}

static void ah_style_init(AhStyle* s, AhStyle* p) {
    memset(s, 0, sizeof(*s));
    s->display = D_INLINE; s->opacity = 255;
    s->color = p ? p->color : 0xFF000000;
    s->fs = p ? p->fs : 16;
    if (p) { s->bold = p->bold; s->italic = p->italic; s->deco = p->deco; s->ws = p->ws; s->lh = p->lh; s->align = p->align; s->list = p->list; s->visibility = p->visibility; }
    else s->list = 1;
    for (int i = 0; i < 4; i++) { s->m[i].u = 1; s->bw[i] = -1; }
    s->shrink = 100; s->aself = -1;
}

static int ah_is_font_prop(int p) { return p == P_FS || p == P_FONT; }

static void ah_compute_one(AluDoc* d, AhNode* n, AhStyle* p) {
    AhStyle* s = &n->st;
    ah_style_init(s, p);
    if (n->tag[0] == '#') { s->display = D_BLOCK; return; }

    /* 옛날식 속성 (align, bgcolor, width, height, color) - 우선순위 가장 낮음 */
    const char* av;
    if ((av = ah_attr(n, "align")) != 0) ah_apply(d, s, p, P_ALIGN, av);
    if ((av = ah_attr(n, "bgcolor")) != 0) ah_apply(d, s, p, P_BGC, av);
    if (ah_eq(n->tag, "font") && (av = ah_attr(n, "color")) != 0) ah_apply(d, s, p, P_COLOR, av);
    if (!ah_eq(n->tag, "canvas")) {
        if ((av = ah_attr(n, "width")) != 0) ah_apply(d, s, p, P_W, av);
        if ((av = ah_attr(n, "height")) != 0) ah_apply(d, s, p, P_H, av);
    }

    AhRule* ms[256]; int nm = 0;
    for (AhRule* r = d->rules; r; r = r->next) if (nm < 256 && ah_match(d, n, &r->sel)) ms[nm++] = r;
    for (int i = 1; i < nm; i++) {
        AhRule* k = ms[i]; int j = i - 1;
        while (j >= 0 && (ms[j]->sel.spec > k->sel.spec || (ms[j]->sel.spec == k->sel.spec && ms[j]->order > k->order))) { ms[j + 1] = ms[j]; j--; }
        ms[j + 1] = k;
    }
    AhDecl inl[48]; int ninl = 0;
    const char* sa = ah_attr(n, "style");
    if (sa) ninl = ah_parse_decls(&d->lmem, sa, ah_len(sa), inl, 48);

    for (int pass = 0; pass < 2; pass++)
        for (int imp = 0; imp < 2; imp++) {
            for (int i = 0; i < nm; i++)
                for (int k = 0; k < ms[i]->nd; k++) {
                    AhDecl* dc = &ms[i]->decls[k];
                    if (dc->imp == imp && ah_is_font_prop(dc->prop) == (pass == 0)) ah_apply(d, s, p, dc->prop, dc->val);
                }
            for (int k = 0; k < ninl; k++)
                if (inl[k].imp == imp && ah_is_font_prop(inl[k].prop) == (pass == 0)) ah_apply(d, s, p, inl[k].prop, inl[k].val);
        }

    for (int i = 0; i < 4; i++) {
        if (!s->bstyle[i]) s->bw[i] = 0;
        else if (s->bw[i] < 0) s->bw[i] = 3;
        if (!(s->bcset & (1 << i))) s->bc[i] = s->color;
    }
    if (ah_eq(n->tag, "html")) d->root_fs = s->fs;
    if (ah_eq(n->tag, "input")) { av = ah_attr(n, "type"); if (av && ah_ieq(av, "hidden")) s->display = D_NONE; }

    int pflex = p && (p->display == D_FLEX || p->display == D_IFLEX);
    if (s->display == D_TABLE) s->display = D_BLOCK;
    if (s->display == D_ROW) { s->display = D_FLEX; }
    if (s->display == D_CELL) { s->display = D_BLOCK; if (!s->w.u && !s->basis.u && !s->grow) { s->grow = 100; s->basis.u = 1; s->basis.v = 0; } }
    if (pflex || s->position >= 2) {
        if (s->display == D_INLINE || s->display == D_IBLOCK || s->display == D_LIST) s->display = D_BLOCK;
        if (s->display == D_IFLEX) s->display = D_FLEX;
    }
}

static void ah_compute(AluDoc* d, AhNode* n, AhStyle* p) {
    if (n->type != AH_ELEM) return;
    ah_compute_one(d, n, p);
    for (AhNode* c = n->first; c; c = c->next) ah_compute(d, c, &n->st);
}

/* ════════════════════════════ 이미지 ════════════════════════════ */
static void ah_resolve(AluDoc* d, const char* href, char* out) {
    if (ah_iprefix(href, "http://") || ah_iprefix(href, "https://")) { ah_cpy(out, href, 256); return; }
    char tmp[512]; tmp[0] = 0;
    if (href[0] != '/' && href[0] != '\\') { ah_cpy(tmp, d->base, 512); ah_cat(tmp, "\\", 512); }
    ah_cat(tmp, href, 512);
    char segs[32][64]; int ns = 0;
    const char* p = tmp;
    while (*p && *p != '?' && *p != '#') {
        while (*p == '/' || *p == '\\') p++;
        if (!*p || *p == '?' || *p == '#') break;
        char seg[64]; int k = 0;
        while (*p && *p != '/' && *p != '\\' && *p != '?' && *p != '#') { if (k < 63) seg[k++] = *p; p++; }
        seg[k] = 0;
        if (ah_eq(seg, ".")) continue;
        if (ah_eq(seg, "..")) { if (ns > 0) ns--; continue; }
        if (ns < 32) ah_cpy(segs[ns++], seg, 64);
    }
    out[0] = 0;
    for (int i = 0; i < ns; i++) { ah_cat(out, "\\", 256); ah_cat(out, segs[i], 256); }
    if (!out[0]) ah_cpy(out, "\\", 256);
}

static int ah_bmp_decode(const u8* b, int len, AhImg* im) {
    if (len < 54 || b[0] != 'B' || b[1] != 'M') return 0;
    u32 off = (u32)b[10] | ((u32)b[11] << 8) | ((u32)b[12] << 16) | ((u32)b[13] << 24);
    int w = (int)((u32)b[18] | ((u32)b[19] << 8) | ((u32)b[20] << 16) | ((u32)b[21] << 24));
    int h = (int)((u32)b[22] | ((u32)b[23] << 8) | ((u32)b[24] << 16) | ((u32)b[25] << 24));
    int bpp = b[28] | (b[29] << 8);
    int top = h < 0; if (h < 0) h = -h;
    if ((bpp != 24 && bpp != 32) || w <= 0 || h <= 0 || w > 8192 || h > 8192) return 0;
    int rs = ((w * (bpp / 8)) + 3) & ~3;
    if ((long long)off + (long long)rs * h > len) return 0;
    im->px = (u32*)efi_malloc((unsigned long long)w * (unsigned long long)h * 4);
    if (!im->px) return 0;
    int any_a = 0;
    for (int y = 0; y < h; y++) {
        const u8* row = b + off + (u32)((top ? y : h - 1 - y) * rs);
        for (int x = 0; x < w; x++) {
            const u8* q = row + x * (bpp / 8);
            u32 a = bpp == 32 ? q[3] : 255; if (bpp == 32 && a) any_a = 1;
            im->px[y * w + x] = (a << 24) | ((u32)q[2] << 16) | ((u32)q[1] << 8) | q[0];
        }
    }
    if (bpp == 32 && !any_a) for (int i = 0; i < w * h; i++) im->px[i] |= 0xFF000000;
    im->w = w; im->h = h;
    return 1;
}

static AhImg* ah_img(AluDoc* d, AhNode* n) {
    if (n->img_done) return n->img;
    n->img_done = 1;
    const char* src = ah_attr(n, "src");
    if (!src || !src[0]) return 0;
    char path[256]; ah_resolve(d, src, path);
    for (AhImg* im = d->imgs; im; im = im->next) if (ah_eq(im->path, path)) { n->img = im; return im; }
    AhImg* im = (AhImg*)ah_alloc(&d->mem, (int)sizeof(AhImg));
    ah_cpy(im->path, path, 256);
    int len = 0; char* buf = Alu_FileReadAll(path, &len);
    if (buf) { ah_bmp_decode((const u8*)buf, len, im); efi_free(buf); }
    im->next = d->imgs; d->imgs = im;
    n->img = im;
    return im;
}

static void ah_img_draw(AhImg* im, int x, int y, int w, int h) {
    if (!im || !im->px || w <= 0 || h <= 0) return;
    int cx0, cy0, cx1, cy1; Alu_GetClip(&cx0, &cy0, &cx1, &cy1);
    int ys = y < cy0 ? cy0 : y, ye = y + h > cy1 ? cy1 : y + h;
    int xs = x < cx0 ? cx0 : x, xe = x + w > cx1 ? cx1 : x + w;
    for (int yy = ys; yy < ye; yy++) {
        int sy = (int)((long long)(yy - y) * im->h / h);
        u32* row = im->px + sy * im->w;
        for (int xx = xs; xx < xe; xx++) Alu_DrawPixel(xx, yy, row[(long long)(xx - x) * im->w / w]);
    }
}

/* ════════════════════════════ 글자 ════════════════════════════ */
static int ah_lhpx(AhStyle* s) { if (s->lh > 0) return s->lh; if (s->lh < 0) return s->fs * (-s->lh) / 100; return s->fs * 125 / 100; }
static int ah_spw(AhStyle* s) { return (int)((float)s->fs * 0.4f); }
static int ah_buf(char* buf, int max, const char* t, int n) {
    int k = 0;
    for (int i = 0; i < n && k < max - 1;) {
        if ((u8)t[i] == 0xC2 && i + 1 < n && (u8)t[i + 1] == 0xA0) { buf[k++] = ' '; i += 2; continue; }
        if (t[i] == '\t') { buf[k++] = ' '; i++; continue; }
        buf[k++] = t[i++];
    }
    buf[k] = 0; return k;
}
static int ah_textw(AhStyle* s, const char* t, int n) {
    char buf[512]; ah_buf(buf, 512, t, n);
    int w = Alu_GetTextWidth(buf, s->fs);
    for (int i = 0; i < n; i++) if (t[i] == '\t') w += ah_spw(s) * 3;
    return w + (s->bold ? 1 : 0);
}

/* ════════════════════════════ 레이아웃 ════════════════════════════ */
static int ah_rl(AhLen L, int base, int dflt) {
    if (L.u == 1) return L.v;
    if (L.u == 2) return base < 0 ? dflt : (int)((long long)base * L.v / 10000);
    return dflt;
}
static int ah_isflex(AhNode* n) { return n->type == AH_ELEM && (n->st.display == D_FLEX || n->st.display == D_IFLEX); }
static int ah_inl(AhNode* c) {
    if (c->type == AH_TEXT) return 1;
    int ds = c->st.display;
    return ds == D_NONE || c->st.position >= 2 || ds == D_INLINE || ds == D_IBLOCK || ds == D_IFLEX;
}
static int ah_hp(AhNode* n) { return n->type == AH_ELEM ? n->st.pad[1] + n->st.pad[3] + n->st.bw[1] + n->st.bw[3] : 0; }
static int ah_vp(AhNode* n) { return n->type == AH_ELEM ? n->st.pad[0] + n->st.pad[2] + n->st.bw[0] + n->st.bw[2] : 0; }

static void ah_intrinsic(AluDoc* d, AhNode* n, int* w, int* h) {
    AhStyle* s = &n->st; *w = 0; *h = 0;
    const char* t = n->tag;
    if (ah_eq(t, "img")) { AhImg* im = ah_img(d, n); if (im) { *w = im->w; *h = im->h; } return; }
    if (ah_eq(t, "input")) {
        const char* ty = ah_attr(n, "type");
        if (ty && (ah_ieq(ty, "checkbox") || ah_ieq(ty, "radio"))) { *w = 14; *h = 14; return; }
        if (ty && (ah_ieq(ty, "submit") || ah_ieq(ty, "button") || ah_ieq(ty, "reset"))) {
            const char* v = ah_attr(n, "value"); if (!v) v = ah_ieq(ty, "reset") ? "Reset" : "Submit";
            *w = ah_textw(s, v, ah_len(v)); *h = ah_lhpx(s); return;
        }
        *w = s->fs * 10; *h = ah_lhpx(s); return;
    }
    if (ah_eq(t, "textarea")) { *w = s->fs * 14; *h = ah_lhpx(s) * 3; return; }
    if (ah_eq(t, "select")) { *w = s->fs * 8; *h = ah_lhpx(s); return; }
    if (ah_eq(t, "canvas")) {
        const char* a = ah_attr(n, "width"); const char* b = ah_attr(n, "height");
        int x; *w = 300; *h = 150;
        if (a && ah_px(d, a, 16, &x)) *w = x;
        if (b && ah_px(d, b, 16, &x)) *h = x;
        return;
    }
    *w = 300; *h = 150;
}

/* 내용이 줄바꿈 없이 들어갈 때의 폭 (border-box) */
static int ah_maxw(AluDoc* d, AhNode* n) {
    if (n->type == AH_TEXT) {
        AhStyle* s = &n->parent->st; const char* t = n->text; int len = ah_len(t);
        int best = 0, cur = 0, i = 0, pre = s->ws == 1 || s->ws == 3, sp = 0;
        while (i < len) {
            if (t[i] == '\n' && pre) { if (cur > best) best = cur; cur = 0; i++; continue; }
            if (ah_sp((u8)t[i])) { if (pre) cur += ah_spw(s); else if (!sp) { cur += ah_spw(s); sp = 1; } i++; continue; }
            int j = i; while (j < len && !ah_sp((u8)t[j])) j++;
            cur += ah_textw(s, t + i, j - i); sp = 0; i = j;
        }
        return cur > best ? cur : best;
    }
    AhStyle* s = &n->st;
    if (s->display == D_NONE || s->position >= 2) return 0;
    int hp = ah_hp(n);
    if (s->w.u == 1) return s->w.v + (s->boxsz ? 0 : hp);
    if (ah_replaced(n)) { int iw, ih; ah_intrinsic(d, n, &iw, &ih); return iw + hp; }
    if (s->display == D_INLINE) { int sum = 0; for (AhNode* c = n->first; c; c = c->next) sum += ah_maxw(d, c); return sum + hp; }
    int best = 0, run = 0;
    if (ah_isflex(n) && s->fdir == 0) {
        int cnt = 0;
        for (AhNode* c = n->first; c; c = c->next) {
            if (c->type == AH_TEXT && ah_blank(c->text)) continue;
            if (c->type == AH_ELEM && (c->st.display == D_NONE || c->st.position >= 2)) continue;
            run += ah_maxw(d, c) + (c->type == AH_ELEM ? ah_rl(c->st.m[1], -1, 0) + ah_rl(c->st.m[3], -1, 0) : 0);
            cnt++;
        }
        if (cnt > 1) run += s->gap * (cnt - 1);
        return run + hp;
    }
    for (AhNode* c = n->first; c; c = c->next) {
        if (c->type == AH_ELEM && ah_eq(c->tag, "br")) { if (run > best) best = run; run = 0; continue; }
        int mw = ah_maxw(d, c) + (c->type == AH_ELEM ? ah_rl(c->st.m[1], -1, 0) + ah_rl(c->st.m[3], -1, 0) : 0);
        if (ah_inl(c)) run += mw;
        else { if (run > best) best = run; run = 0; if (mw > best) best = mw; }
    }
    if (run > best) best = run;
    return best + hp;
}

static void ah_layout(AluDoc* d, AhNode* n, int x, int y, int cbw, int cbh, int fw, int fh);
static int ah_layout_inline(AluDoc* d, AhNode* owner, AhNode* first, AhNode* last, int cx, int cy, int cw, int defh);

typedef struct { int kind; AhNode* node; AhNode* link; const char* s; int len, w, h, fw; } AhItem;
enum { IK_WORD = 1, IK_SPACE, IK_BREAK, IK_ATOM, IK_BLOCK };
typedef struct { AluDoc* d; AhItem* it; int n, cap, lastsp; } AhIL;

static AhItem* ah_il_push(AhIL* L) {
    if (L->n >= L->cap) {
        int nc = L->cap ? L->cap * 2 : 64;
        AhItem* ni = (AhItem*)ah_alloc(&L->d->lmem, (int)sizeof(AhItem) * nc);
        if (L->n) memcpy(ni, L->it, sizeof(AhItem) * (unsigned long long)L->n);
        L->it = ni; L->cap = nc;
    }
    AhItem* r = &L->it[L->n++]; memset(r, 0, sizeof(*r)); return r;
}
static void ah_il_insert(AhIL* L, int at, AhItem* src) {
    AhItem tmp = *src;
    ah_il_push(L);
    for (int i = L->n - 1; i > at; i--) L->it[i] = L->it[i - 1];
    L->it[at] = tmp;
}

static void ah_collect(AluDoc* d, AhIL* L, AhNode* n, AhNode* link) {
    if (n->type == AH_TEXT) {
        AhNode* sn = n->parent; AhStyle* s = &sn->st;
        const char* t = n->text; int len = ah_len(t), ws = s->ws, lh = ah_lhpx(s), i = 0;
        while (i < len) {
            char ch = t[i];
            if (ch == '\n' && (ws == 1 || ws == 3)) { AhItem* it = ah_il_push(L); it->kind = IK_BREAK; it->node = sn; it->h = lh; i++; L->lastsp = 1; continue; }
            if (ah_sp((u8)ch)) {
                int j = i, cnt = 0;
                while (j < len && ah_sp((u8)t[j]) && !(t[j] == '\n' && (ws == 1 || ws == 3))) { if (t[j] == ' ') cnt++; else if (t[j] == '\t') cnt += 4; j++; }
                if (ws == 1 || ws == 3) {
                    AhItem* it = ah_il_push(L); it->kind = ws == 1 ? IK_WORD : IK_SPACE; it->node = sn; it->link = link;
                    it->s = t + i; it->len = j - i; it->w = cnt * ah_spw(s); it->h = lh;
                    if (ws == 1) { it->s = " "; it->len = 0; }
                    L->lastsp = 1;
                } else if (!L->lastsp) {
                    AhItem* it = ah_il_push(L); it->kind = IK_SPACE; it->node = sn; it->link = link; it->s = " "; it->len = 1; it->w = ah_spw(s); it->h = lh;
                    L->lastsp = 1;
                }
                i = j; continue;
            }
            int j = i; while (j < len && !ah_sp((u8)t[j])) j++;
            AhItem* it = ah_il_push(L); it->kind = IK_WORD; it->node = sn; it->link = link;
            it->s = t + i; it->len = j - i; it->w = ah_textw(s, t + i, j - i); it->h = lh;
            L->lastsp = 0; i = j;
        }
        return;
    }
    AhStyle* s = &n->st;
    if (s->display == D_NONE) return;
    if (s->position >= 2) { ah_queue_abs(d, n); return; }
    if (ah_eq(n->tag, "br")) { AhItem* it = ah_il_push(L); it->kind = IK_BREAK; it->node = n; it->h = ah_lhpx(s); L->lastsp = 1; return; }
    if (s->display == D_INLINE && !ah_replaced(n)) {
        AhNode* lk = (ah_eq(n->tag, "a") && ah_attr(n, "href")) ? n : link;
        for (AhNode* c = n->first; c; c = c->next) ah_collect(d, L, c, lk);
        return;
    }
    AhItem* it = ah_il_push(L);
    it->node = n; it->link = link;
    if (s->display == D_IBLOCK || s->display == D_IFLEX || s->display == D_INLINE) { it->kind = IK_ATOM; L->lastsp = 0; }
    else { it->kind = IK_BLOCK; L->lastsp = 1; }
}

static void ah_addfrag(AluDoc* d, AhNode* o, AhItem* it, int x, int y) {
    if (o->nfrags >= o->cfrags) {
        int nc = o->cfrags ? o->cfrags * 2 : 16;
        AhFrag* nf = (AhFrag*)ah_alloc(&d->lmem, (int)sizeof(AhFrag) * nc);
        if (o->nfrags) memcpy(nf, o->frags, sizeof(AhFrag) * (unsigned long long)o->nfrags);
        o->frags = nf; o->cfrags = nc;
    }
    AhFrag* f = &o->frags[o->nfrags++];
    f->node = it->node; f->link = it->link; f->s = it->s; f->len = it->len;
    f->x = x; f->y = y; f->w = it->w; f->h = it->h; f->space = it->kind == IK_SPACE;
}

static int ah_layout_inline(AluDoc* d, AhNode* owner, AhNode* first, AhNode* last, int cx, int cy, int cw, int defh) {
    AhIL L; memset(&L, 0, sizeof(L)); L.d = d; L.lastsp = 1;
    AhNode* link0 = 0;
    for (AhNode* q = owner; q; q = q->parent) if (q->type == AH_ELEM && ah_eq(q->tag, "a") && ah_attr(q, "href")) { link0 = q; break; }
    for (AhNode* c = first; c; c = c->next) { ah_collect(d, &L, c, link0); if (c == last) break; }
    if (!L.n) return 0;

    for (int i = 0; i < L.n; i++) {
        AhItem* it = &L.it[i];
        if (it->kind != IK_ATOM) continue;
        AhNode* a = it->node; AhStyle* s = &a->st;
        int fw = -1;
        if (!s->w.u && !ah_replaced(a)) {
            int pref = ah_maxw(d, a);
            int av = cw - ah_rl(s->m[1], cw, 0) - ah_rl(s->m[3], cw, 0);
            fw = pref < av ? pref : av; if (fw < 0) fw = 0;
        }
        ah_layout(d, a, 0, 0, cw, -1, fw, -1);
        it->fw = fw;
        it->w = a->bw + a->m[1] + a->m[3];
        it->h = a->bh + a->m[0] + a->m[2];
    }

    AhStyle* os = owner->type == AH_ELEM ? &owner->st : &owner->parent->st;
    int y = 0, i = 0;
    while (i < L.n) {
        while (i < L.n && L.it[i].kind == IK_SPACE) i++;
        if (i >= L.n) break;
        if (L.it[i].kind == IK_BLOCK) {
            AhNode* b = L.it[i].node;
            ah_layout(d, b, cx, cy + y, cw, defh, -1, -1);
            y = b->by + b->bh + b->m[2] - cy;
            i++; continue;
        }
        int ls = i, x = 0, lastsp = -1, brk = 0;
        while (i < L.n) {
            AhItem* it = &L.it[i];
            if (it->kind == IK_BREAK) { brk = 1; break; }
            if (it->kind == IK_BLOCK) break;
            if (it->kind == IK_SPACE) { lastsp = i; x += it->w; i++; continue; }
            int ws = it->node ? it->node->st.ws : 0;
            int wrap = !(ws == 1 || ws == 2);
            if (wrap && x + it->w > cw && i > ls) {
                if (lastsp > ls) i = lastsp;
                break;
            }
            if (wrap && it->kind == IK_WORD && it->w > cw && i == ls && it->len > 1) {
                AhStyle* s = &it->node->st;
                int k = 0, kk = 0;
                while (k < it->len) {
                    int nk = k + 1; while (nk < it->len && (it->s[nk] & 0xC0) == 0x80) nk++;
                    if (kk > 0 && ah_textw(s, it->s, nk) > cw) break;
                    kk = nk; k = nk;
                }
                if (kk > 0 && kk < it->len) {
                    AhItem rest = *it;
                    rest.s = it->s + kk; rest.len = it->len - kk; rest.w = ah_textw(s, rest.s, rest.len);
                    it->len = kk; it->w = ah_textw(s, it->s, kk);
                    ah_il_insert(&L, i + 1, &rest);
                    it = &L.it[i];
                    x += it->w; i++;
                    break;
                }
            }
            x += it->w; i++;
        }
        int e = i; while (e > ls && L.it[e - 1].kind == IK_SPACE) e--;
        int lw = 0, lh = 0;
        for (int k = ls; k < e; k++) { lw += L.it[k].w; if (L.it[k].h > lh) lh = L.it[k].h; }
        if (e > ls || brk) {
            if (brk && e == ls) lh = L.it[i].h;
            if (!lh) lh = ah_lhpx(os);
            int off = 0;
            if (os->align == 1) off = (cw - lw) / 2; else if (os->align == 2) off = cw - lw;
            if (off < 0) off = 0;
            int xx = cx + off;
            for (int k = ls; k < e; k++) {
                AhItem* it = &L.it[k];
                int iy = cy + y + lh - it->h;
                if (it->kind == IK_ATOM) ah_layout(d, it->node, xx, iy, cw, -1, it->fw, -1);
                else ah_addfrag(d, owner, it, xx, iy);
                xx += it->w;
            }
            y += lh;
        }
        if (brk) i++;
    }
    return y;
}

static int ah_layout_flow(AluDoc* d, AhNode* n, int cx, int cy, int cw, int defh) {
    int y = cy, pmb = 0, started = 0;
    AhNode* c = n->first;
    while (c) {
        if (ah_inl(c)) {
            AhNode* e = c; while (e->next && ah_inl(e->next)) e = e->next;
            int h = ah_layout_inline(d, n, c, e, cx, y + pmb, cw, defh);
            if (h > 0) { y += pmb + h; pmb = 0; started = 1; }
            c = e->next; continue;
        }
        int mt = ah_rl(c->st.m[0], cw, 0);
        int gap = started ? (pmb > mt ? pmb : mt) : mt;
        if (started && pmb < 0 && mt < 0) gap = pmb < mt ? pmb : mt;
        else if (started && (pmb < 0 || mt < 0)) gap = pmb + mt;
        ah_layout(d, c, cx, y + gap - mt, cw, defh, -1, -1);
        y = c->by + c->bh; pmb = c->m[2]; started = 1;
        c = c->next;
    }
    return y + pmb - cy;
}

static int ah_fitem(AhNode* c) {
    if (c->type == AH_TEXT) return !ah_blank(c->text);
    return c->st.display != D_NONE && c->st.position < 2;
}
static void ah_item_layout(AluDoc* d, AhNode* c, int x, int y, int cbw, int cbh, int fw, int fh) {
    if (c->type == AH_TEXT) {
        c->frags = 0; c->nfrags = c->cfrags = 0;
        int w = fw >= 0 ? fw : cbw;
        int h = ah_layout_inline(d, c, c, c, x, y, w, -1);
        c->bx = x; c->by = y; c->bw = w; c->bh = fh >= 0 ? fh : h;
        c->m[0] = c->m[1] = c->m[2] = c->m[3] = 0;
        return;
    }
    ah_layout(d, c, x, y, cbw, cbh, fw, fh);
}

static int ah_layout_flex(AluDoc* d, AhNode* n, int cx, int cy, int cw, int defh) {
    AhStyle* s = &n->st; int gap = s->gap, ni = 0;
    for (AhNode* c = n->first; c; c = c->next) {
        if (c->type == AH_ELEM && c->st.position >= 2 && c->st.display) { ah_queue_abs(d, c); continue; }
        if (ah_fitem(c)) ni++;
    }
    if (!ni) return 0;
    AhNode** items = (AhNode**)ah_alloc(&d->lmem, (int)sizeof(AhNode*) * ni);
    int* mg = (int*)ah_alloc(&d->lmem, (int)sizeof(int) * ni * 4);
    int* base = (int*)ah_alloc(&d->lmem, (int)sizeof(int) * ni);
    int* fin = (int*)ah_alloc(&d->lmem, (int)sizeof(int) * ni);
    int* fwv = (int*)ah_alloc(&d->lmem, (int)sizeof(int) * ni);
    ni = 0;
    for (AhNode* c = n->first; c; c = c->next) if (!(c->type == AH_ELEM && c->st.position >= 2) && ah_fitem(c)) items[ni++] = c;
    for (int k = 0; k < ni; k++)
        for (int q = 0; q < 4; q++) mg[k * 4 + q] = items[k]->type == AH_ELEM ? ah_rl(items[k]->st.m[q], cw, 0) : 0;
#define AH_GROW(k)   (items[k]->type == AH_ELEM ? items[k]->st.grow : 0)
#define AH_SHRINK(k) (items[k]->type == AH_ELEM ? items[k]->st.shrink : 100)
#define AH_ALIGN(k)  ((items[k]->type == AH_ELEM && items[k]->st.aself >= 0) ? items[k]->st.aself : s->aitems)

    if (s->fdir == 0) {
        for (int k = 0; k < ni; k++) {
            AhNode* c = items[k]; int b;
            if (c->type == AH_ELEM && c->st.basis.u) { b = ah_rl(c->st.basis, cw, 0); if (!c->st.boxsz) b += ah_hp(c); }
            else if (c->type == AH_ELEM && c->st.w.u) { b = ah_rl(c->st.w, cw, 0); if (!c->st.boxsz) b += ah_hp(c); }
            else b = ah_maxw(d, c);
            if (c->type == AH_ELEM && c->st.minw.u) { int mn = ah_rl(c->st.minw, cw, 0) + (c->st.boxsz ? 0 : ah_hp(c)); if (b < mn) b = mn; }
            base[k] = b;
        }
        int y = cy, li = 0, total = 0;
        while (li < ni) {
            int le = li, sum = 0;
            while (le < ni) {
                int o = base[le] + mg[le * 4 + 1] + mg[le * 4 + 3] + (le > li ? gap : 0);
                if (s->fwrap && le > li && sum + o > cw) break;
                sum += o; le++;
            }
            int fr = cw - sum, G = 0; long long S = 0;
            for (int k = li; k < le; k++) { fin[k] = base[k]; G += AH_GROW(k); S += (long long)AH_SHRINK(k) * base[k]; }
            if (fr > 0 && G > 0) {
                int rem = fr, lastg = -1;
                for (int k = li; k < le; k++) if (AH_GROW(k)) { int add = (int)((long long)fr * AH_GROW(k) / G); fin[k] += add; rem -= add; lastg = k; }
                if (lastg >= 0) fin[lastg] += rem;
                fr = 0;
            } else if (fr < 0 && S > 0) {
                for (int k = li; k < le; k++) {
                    int sh = (int)((long long)(-fr) * AH_SHRINK(k) * base[k] / S);
                    int mn = 0;
                    if (items[k]->type == AH_ELEM && items[k]->st.minw.u) mn = ah_rl(items[k]->st.minw, cw, 0);
                    fin[k] -= sh; if (fin[k] < mn) fin[k] = mn;
                }
                fr = 0;
            }
            if (fr < 0) fr = 0;
            int cnt = le - li, x0 = 0, between = 0;
            if (s->justify == 1) x0 = fr / 2;
            else if (s->justify == 2) x0 = fr;
            else if (s->justify == 3 && cnt > 1) between = fr / (cnt - 1);
            else if (s->justify == 4) { between = fr / cnt; x0 = between / 2; }
            else if (s->justify == 5) { between = fr / (cnt + 1); x0 = between; }

            int lineh = 0, x = cx + x0;
            for (int k = li; k < le; k++) {
                ah_item_layout(d, items[k], x, y, cw, defh, fin[k], -1);
                int oh = items[k]->bh + mg[k * 4] + mg[k * 4 + 2];
                if (oh > lineh) lineh = oh;
                x += fin[k] + mg[k * 4 + 1] + mg[k * 4 + 3] + gap + between;
            }
            if (!s->fwrap && defh >= 0) lineh = defh;
            x = cx + x0;
            for (int k = li; k < le; k++) {
                AhNode* c = items[k]; int al = AH_ALIGN(k);
                int oh = c->bh + mg[k * 4] + mg[k * 4 + 2], yy = y, fh = -1, need = 0;
                if (al == 0) { int autoh = c->type == AH_TEXT || !c->st.h.u; if (autoh && oh != lineh) { fh = lineh - mg[k * 4] - mg[k * 4 + 2]; need = 1; } }
                else if (al == 2) { yy = y + (lineh - oh) / 2; need = yy != y; }
                else if (al == 3) { yy = y + lineh - oh; need = yy != y; }
                if (need) ah_item_layout(d, c, x, yy, cw, defh, fin[k], fh);
                x += fin[k] + mg[k * 4 + 1] + mg[k * 4 + 3] + gap + between;
            }
            y += lineh; total += lineh; li = le;
            if (li < ni) { y += gap; total += gap; }
        }
        return total;
    }

    /* column */
    int sum = 0, G = 0; long long S = 0;
    for (int k = 0; k < ni; k++) {
        AhNode* c = items[k]; int al = AH_ALIGN(k), fw = -1;
        int av = cw - mg[k * 4 + 1] - mg[k * 4 + 3];
        if (c->type == AH_TEXT) fw = cw;
        else if (!c->st.w.u) { if (al == 0) fw = av; else { int p = ah_maxw(d, c); fw = p < av ? p : av; } }
        if (fw < 0 && c->type == AH_TEXT) fw = 0;
        fwv[k] = fw;
        ah_item_layout(d, c, cx, cy, cw, defh, fw, -1);
        int b = c->bh;
        if (c->type == AH_ELEM && c->st.basis.u && defh >= 0) { b = ah_rl(c->st.basis, defh, b); if (!c->st.boxsz && c->st.basis.u) b += ah_vp(c); }
        base[k] = b; fin[k] = b;
        sum += b + mg[k * 4] + mg[k * 4 + 2] + (k ? gap : 0);
        G += AH_GROW(k);
        if (c->type == AH_ELEM && c->st.overflow) S += (long long)AH_SHRINK(k) * b;
    }
    int fr = defh >= 0 ? defh - sum : 0;
    if (fr > 0 && G > 0) {
        int rem = fr, lastg = -1;
        for (int k = 0; k < ni; k++) if (AH_GROW(k)) { int add = (int)((long long)fr * AH_GROW(k) / G); fin[k] += add; rem -= add; lastg = k; }
        if (lastg >= 0) fin[lastg] += rem;
        fr = 0;
    } else if (fr < 0 && S > 0) {
        for (int k = 0; k < ni; k++) if (items[k]->type == AH_ELEM && items[k]->st.overflow) {
            int sh = (int)((long long)(-fr) * AH_SHRINK(k) * base[k] / S);
            fin[k] -= sh; if (fin[k] < 0) fin[k] = 0;
        }
        fr = 0;
    }
    if (fr < 0) fr = 0;
    int y0 = 0, between = 0;
    if (s->justify == 1) y0 = fr / 2;
    else if (s->justify == 2) y0 = fr;
    else if (s->justify == 3 && ni > 1) between = fr / (ni - 1);
    else if (s->justify == 4) { between = fr / ni; y0 = between / 2; }
    else if (s->justify == 5) { between = fr / (ni + 1); y0 = between; }
    int y = cy + y0, end = cy;
    for (int k = 0; k < ni; k++) {
        AhNode* c = items[k]; int al = AH_ALIGN(k), x = cx;
        int ow = c->bw + mg[k * 4 + 1] + mg[k * 4 + 3];
        if (al == 2) x = cx + (cw - ow) / 2; else if (al == 3) x = cx + cw - ow;
        ah_item_layout(d, c, x, y, cw, defh, fwv[k], fin[k] != base[k] || (c->type == AH_ELEM && c->st.basis.u) ? fin[k] : -1);
        end = c->by + c->bh + mg[k * 4 + 2];
        y = end + gap + between;
    }
#undef AH_GROW
#undef AH_SHRINK
#undef AH_ALIGN
    return end - cy;
}

static void ah_layout(AluDoc* d, AhNode* n, int x, int y, int cbw, int cbh, int fw, int fh) {
    AhStyle* s = &n->st;
    int bl = s->bw[3], br = s->bw[1], bt = s->bw[0], bb = s->bw[2];
    int hp = ah_hp(n), vp = ah_vp(n);
    int ml = ah_rl(s->m[3], cbw, 0), mr = ah_rl(s->m[1], cbw, 0), mt = ah_rl(s->m[0], cbw, 0), mb = ah_rl(s->m[2], cbw, 0);
    int repl = ah_replaced(n), iw = 0, ih = 0;
    if (repl) ah_intrinsic(d, n, &iw, &ih);

    int W;
    if (fw >= 0) W = fw;
    else if (s->w.u) { W = ah_rl(s->w, cbw, 0); if (!s->boxsz) W += hp; }
    else if (repl) {
        if (s->h.u == 1 && ih > 0) { int hh = s->h.v - (s->boxsz ? vp : 0); iw = (int)((long long)iw * hh / ih); }
        W = iw + hp;
    }
    else W = cbw - ml - mr;
    if (fw < 0) {
        if (s->maxw.u) { int mx = ah_rl(s->maxw, cbw, 1 << 29); if (mx < (1 << 29)) { if (!s->boxsz) mx += hp; if (W > mx) W = mx; } }
        if (s->minw.u) { int mn = ah_rl(s->minw, cbw, 0); if (!s->boxsz) mn += hp; if (W < mn) W = mn; }
    }
    if (W < hp) W = hp;
    if (fw < 0 && cbw >= 0 && (s->w.u || s->maxw.u)) {
        int fr = cbw - W - ml - mr;
        if (fr > 0) {
            if (s->m[3].u == 0 && s->m[1].u == 0) { ml += fr / 2; mr += fr - fr / 2; }
            else if (s->m[3].u == 0) ml += fr;
        }
    }
    n->m[0] = mt; n->m[1] = mr; n->m[2] = mb; n->m[3] = ml;
    n->bx = x + ml; n->by = y + mt; n->bw = W;
    int cx = n->bx + bl + s->pad[3], cy = n->by + bt + s->pad[0], cw = W - hp;
    if (cw < 0) cw = 0;

    int defh = -1;
    if (fh >= 0) defh = fh - vp;
    else if (s->h.u == 1 || (s->h.u == 2 && cbh >= 0)) { defh = ah_rl(s->h, cbh, 0); if (s->boxsz) defh -= vp; }
    if (defh >= 0 || fh >= 0 || s->h.u) {
        if (defh >= 0 && fh < 0) {
            if (s->maxh.u == 1) { int mx = s->maxh.v - (s->boxsz ? vp : 0); if (defh > mx) defh = mx; }
            if (s->minh.u == 1) { int mn = s->minh.v - (s->boxsz ? vp : 0); if (defh < mn) defh = mn; }
        }
        if (defh < -1) defh = 0;
    }

    n->frags = 0; n->nfrags = n->cfrags = 0;
    int ch;
    if (repl) {
        ch = ih;
        if (ah_eq(n->tag, "img") && iw > 0 && (s->w.u || fw >= 0) && !s->h.u && fh < 0) {
            int ow = 0, oh = 0; ah_intrinsic(d, n, &ow, &oh);
            if (ow > 0) ch = (int)((long long)oh * cw / ow);
        }
    }
    else if (ah_isflex(n)) ch = ah_layout_flex(d, n, cx, cy, cw, defh);
    else ch = ah_layout_flow(d, n, cx, cy, cw, defh);
    n->scroll_h = ch;

    int H;
    if (fh >= 0) H = fh;
    else if (defh >= 0) H = defh + vp;
    else {
        H = ch + vp;
        if (s->minh.u) { int mn = ah_rl(s->minh, cbh, 0) + (s->boxsz ? 0 : vp); if (H < mn) H = mn; }
        if (s->maxh.u) { int mx = ah_rl(s->maxh, cbh, 1 << 29); if (mx < (1 << 29)) { mx += s->boxsz ? 0 : vp; if (H > mx) H = mx; } }
    }
    n->bh = H;

    n->rx = n->ry = 0;
    if (s->position == 1) {
        if (s->inset[3].u) n->rx = ah_rl(s->inset[3], cbw, 0); else if (s->inset[1].u) n->rx = -ah_rl(s->inset[1], cbw, 0);
        if (s->inset[0].u) n->ry = ah_rl(s->inset[0], cbh, 0); else if (s->inset[2].u) n->ry = -ah_rl(s->inset[2], cbh, 0);
    }
    if (s->overflow) { int mxs = ch - (H - vp); if (mxs < 0) mxs = 0; if (n->scroll > mxs) n->scroll = mxs; if (n->scroll < 0) n->scroll = 0; }
}

static void ah_queue_abs(AluDoc* d, AhNode* n) {
    if (n->abs_pass == d->pass) return;
    n->abs_pass = d->pass;
    if (d->nabs >= d->cabs) {
        int nc = d->cabs ? d->cabs * 2 : 16;
        AhNode** q = (AhNode**)ah_alloc(&d->lmem, (int)sizeof(AhNode*) * nc);
        if (d->nabs) memcpy(q, d->absq, sizeof(AhNode*) * (unsigned long long)d->nabs);
        d->absq = q; d->cabs = nc;
    }
    d->absq[d->nabs++] = n;
}

static void ah_layout_abs(AluDoc* d) {
    for (int i = 0; i < d->nabs; i++) {
        AhNode* a = d->absq[i]; AhStyle* s = &a->st;
        AhNode* cb = a->parent;
        while (cb && cb->tag[0] != '#' && cb->st.position == 0) cb = cb->parent;
        int X0 = 0, Y0 = 0, CW = d->vw, CH = d->vh;
        if (s->position != 3 && cb && cb->tag[0] != '#') {
            X0 = cb->bx + cb->st.bw[3]; Y0 = cb->by + cb->st.bw[0];
            CW = cb->bw - cb->st.bw[3] - cb->st.bw[1]; CH = cb->bh - cb->st.bw[0] - cb->st.bw[2];
        }
        int hasL = s->inset[3].u != 0, hasR = s->inset[1].u != 0, hasT = s->inset[0].u != 0, hasB = s->inset[2].u != 0;
        int L = ah_rl(s->inset[3], CW, 0), R = ah_rl(s->inset[1], CW, 0), T = ah_rl(s->inset[0], CH, 0), B = ah_rl(s->inset[2], CH, 0);
        int ml = ah_rl(s->m[3], CW, 0), mr = ah_rl(s->m[1], CW, 0), mt = ah_rl(s->m[0], CW, 0), mb = ah_rl(s->m[2], CW, 0);
        int fw = -1, fh = -1;
        if (!s->w.u) {
            if (hasL && hasR) fw = CW - L - R - ml - mr;
            else { int p = ah_maxw(d, a), av = CW - (hasL ? L : 0) - ml - mr; fw = p < av ? p : av; }
            if (fw < 0) fw = 0;
        }
        if (!s->h.u && hasT && hasB) { fh = CH - T - B - mt - mb; if (fh < 0) fh = 0; }
        int x = hasL ? X0 + L : X0, y = hasT ? Y0 + T : Y0;
        ah_layout(d, a, x, y, CW, CH, fw, fh);
        if ((!hasL && hasR) || (!hasT && hasB)) {
            if (!hasL && hasR) x = X0 + CW - R - a->bw - ml - mr;
            if (!hasT && hasB) y = Y0 + CH - B - a->bh - mt - mb;
            ah_layout(d, a, x, y, CW, CH, fw, fh);
        }
    }
}

static void ah_relayout(AluDoc* d) {
    ah_arena_free(&d->lmem);
    d->absq = 0; d->nabs = d->cabs = 0; d->pass++;
    ah_compute(d, d->root, 0);
    d->root->st.h.u = 1; d->root->st.h.v = d->vh;
    ah_layout(d, d->root, 0, 0, d->vw, d->vh, d->vw, -1);
    ah_layout_abs(d);
    d->content_h = d->root->scroll_h > d->root->bh ? d->root->scroll_h : d->root->bh;
    d->dirty = 0;
}

/* ════════════════════════════ 그리기 ════════════════════════════ */
static u32 ah_opa(u32 c, int op) { if (op >= 255) return c; u32 a = ((c >> 24) * (u32)op) / 255; return (a << 24) | (c & 0xFFFFFF); }

static int ah_corner(int r, int row, int h) {   /* 둥근 모서리에서 이 줄의 안쪽 들여쓰기 */
    if (r <= 0) return 0;
    int dy = -1;
    if (row < r) dy = r - row;
    else if (row >= h - r) dy = row - (h - r) + 1;
    if (dy < 0) return 0;
    int dd = r * r - (dy * 2 - 1) * (dy * 2 - 1) / 4;
    return r - ah_isqrt(dd < 0 ? 0 : dd);
}
static void ah_fill_rr(int x, int y, int w, int h, int r, u32 c) {
    if (w <= 0 || h <= 0 || !(c >> 24)) return;
    if (r > w / 2) r = w / 2; if (r > h / 2) r = h / 2;
    if (r <= 0) { Alu_DrawRect(x, y, w, h, c); return; }
    int cx0, cy0, cx1, cy1; Alu_GetClip(&cx0, &cy0, &cx1, &cy1);
    int ys = y < cy0 ? cy0 : y, ye = y + h > cy1 ? cy1 : y + h;
    for (int yy = ys; yy < ye; yy++) {
        int in = ah_corner(r, yy - y, h);
        Alu_DrawRect(x + in, yy, w - in * 2, 1, c);
    }
    if (ys >= ye) Alu_DrawRect(x, y, w, h, 0);  /* 내용 높이 측정용 */
}
static void ah_ring_rr(int x, int y, int w, int h, int r, int bw, u32 c) {
    if (w <= 0 || h <= 0 || bw <= 0 || !(c >> 24)) return;
    if (r > w / 2) r = w / 2; if (r > h / 2) r = h / 2;
    int ir = r - bw; if (ir < 0) ir = 0;
    int cx0, cy0, cx1, cy1; Alu_GetClip(&cx0, &cy0, &cx1, &cy1);
    int ys = y < cy0 ? cy0 : y, ye = y + h > cy1 ? cy1 : y + h;
    for (int yy = ys; yy < ye; yy++) {
        int row = yy - y, o = ah_corner(r, row, h);
        if (row < bw || row >= h - bw) { Alu_DrawRect(x + o, yy, w - o * 2, 1, c); continue; }
        int i = bw + ah_corner(ir, row - bw, h - bw * 2);
        Alu_DrawRect(x + o, yy, i - o, 1, c);
        Alu_DrawRect(x + w - i, yy, i - o, 1, c);
    }
}

static void ah_paint_frags(AluDoc* d, AhNode* o, int ox, int oy, int op) {
    (void)d;
    int cx0, cy0, cx1, cy1; Alu_GetClip(&cx0, &cy0, &cx1, &cy1);
    char buf[512];
    for (int i = 0; i < o->nfrags; i++) {
        AhFrag* f = &o->frags[i];
        int fx = f->x + ox, fy = f->y + oy;
        if (fy >= cy1 || fy + f->h <= cy0 || fx >= cx1 || fx + f->w <= cx0) continue;
        AhStyle* s = &f->node->st;
        if (s->visibility) continue;
        if (s->display == D_INLINE && (s->bg >> 24)) Alu_DrawRect(fx, fy, f->w, f->h, ah_opa(s->bg, op));
        int ty = fy + (f->h - s->fs) / 2;
        u32 col = s->color;
        if (!f->space && f->len > 0) {
            ah_buf(buf, 512, f->s, f->len);
            Alu_DrawString(fx, ty, buf, col, s->fs);
            if (s->bold) Alu_DrawString(fx + 1, ty, buf, col, s->fs);
        }
        int th = s->fs / 16 > 0 ? s->fs / 16 : 1;
        if (s->deco & 1) Alu_DrawRect(fx, ty + s->fs * 92 / 100, f->w, th, ah_opa(col, op));
        if (s->deco & 2) Alu_DrawRect(fx, ty + s->fs * 55 / 100, f->w, th, ah_opa(col, op));
    }
}

static int ah_li_index(AhNode* n) {
    int k = 1;
    for (AhNode* p = n->prev; p; p = p->prev) if (p->type == AH_ELEM && p->st.display == D_LIST) k++;
    if (n->parent) { const char* st = ah_attr(n->parent, "start"); if (st) { const char* q = st; int x; if (ah_num(&q, &x)) k += x / 100 - 1; } }
    return k;
}

static void ah_paint_replaced(AluDoc* d, AhNode* n, int x, int y, int w, int h, int op) {
    AhStyle* s = &n->st;
    const char* t = n->tag;
    if (ah_eq(t, "img")) { ah_img_draw(ah_img(d, n), x, y, w, h); return; }
    if (ah_eq(t, "input")) {
        const char* ty = ah_attr(n, "type");
        if (ty && ah_ieq(ty, "checkbox")) { if (ah_attr(n, "checked")) { ah_fill_rr(x + 2, y + 2, w - 4, h - 4, 2, ah_opa(0xFF1976D2, op)); } return; }
        if (ty && ah_ieq(ty, "radio")) { if (ah_attr(n, "checked")) ah_fill_rr(x + w / 4, y + h / 4, w / 2, h / 2, w, ah_opa(0xFF1976D2, op)); return; }
        const char* v = ah_attr(n, "value"); u32 col = s->color;
        int btn = ty && (ah_ieq(ty, "submit") || ah_ieq(ty, "button") || ah_ieq(ty, "reset"));
        if (btn && !v) v = ah_ieq(ty, "reset") ? "Reset" : "Submit";
        if (!v || !v[0]) { v = ah_attr(n, "placeholder"); col = 0xFF9E9E9E; }
        if (!v) return;
        char buf[256];
        if (ty && ah_ieq(ty, "password")) { int k = 0, l = ah_len(v); while (k < l && k < 255) buf[k++] = '*'; buf[k] = 0; }
        else ah_buf(buf, 256, v, ah_len(v));
        int tw = Alu_GetTextWidth(buf, s->fs);
        int tx = btn ? x + (w - tw) / 2 : x;
        Alu_PushClip(x, y, w, h);
        Alu_DrawString(tx, y + (h - s->fs) / 2, buf, col, s->fs);
        Alu_PopClip();
        return;
    }
    if (ah_eq(t, "textarea")) {
        const char* v = n->first && n->first->type == AH_TEXT ? n->first->text : ah_attr(n, "placeholder");
        if (!v) return;
        Alu_PushClip(x, y, w, h);
        Alu_DrawString(x, y + 2, v, n->first ? s->color : 0xFF9E9E9E, s->fs);
        Alu_PopClip();
        return;
    }
    if (ah_eq(t, "select")) {
        AhNode* opt = 0;
        for (AhNode* c = n->first; c; c = c->next) if (c->type == AH_ELEM && ah_eq(c->tag, "option")) { if (!opt || ah_attr(c, "selected")) opt = c; }
        Alu_PushClip(x, y, w, h);
        if (opt && opt->first && opt->first->type == AH_TEXT) { char buf[256]; ah_buf(buf, 256, opt->first->text, ah_len(opt->first->text)); Alu_DrawString(x, y + (h - s->fs) / 2, buf, s->color, s->fs); }
        Alu_DrawString(x + w - s->fs, y + (h - s->fs) / 2, "v", s->color, s->fs);
        Alu_PopClip();
    }
}

static void ah_paint(AluDoc* d, AhNode* n, int ox, int oy, int op) {
    if (n->type == AH_TEXT) { if (n->nfrags) ah_paint_frags(d, n, ox, oy, op); return; }
    AhStyle* s = &n->st;
    if (s->display == D_NONE) return;
    ox += n->rx; oy += n->ry;
    op = op * s->opacity / 255;
    if (op <= 0) return;
    int x = n->bx + ox, y = n->by + oy, w = n->bw, h = n->bh;
    int bl = s->bw[3], br = s->bw[1], bt = s->bw[0], bb = s->bw[2];
    if (!s->visibility && n->tag[0] != '#') {
        int r = s->radius >= 0 ? s->radius : (w < h ? w : h) * (-s->radius) / 100;
        if (s->bg >> 24) ah_fill_rr(x, y, w, h, r, ah_opa(s->bg, op));
        int uni = bl == br && bl == bt && bl == bb && s->bc[0] == s->bc[1] && s->bc[0] == s->bc[2] && s->bc[0] == s->bc[3];
        if (r > 0 && uni && bl > 0) ah_ring_rr(x, y, w, h, r, bl, ah_opa(s->bc[0], op));
        else {
            if (bt) Alu_DrawRect(x, y, w, bt, ah_opa(s->bc[0], op));
            if (bb) Alu_DrawRect(x, y + h - bb, w, bb, ah_opa(s->bc[2], op));
            if (bl) Alu_DrawRect(x, y + bt, bl, h - bt - bb, ah_opa(s->bc[3], op));
            if (br) Alu_DrawRect(x + w - br, y + bt, br, h - bt - bb, ah_opa(s->bc[1], op));
        }
        if (s->display == D_LIST && s->list) {
            int lh = ah_lhpx(s), my = y + bt + s->pad[0];
            if (s->list == 2) {
                char num[16]; IntToString(ah_li_index(n), num); ah_cat(num, ".", 16);
                int tw = Alu_GetTextWidth(num, s->fs);
                Alu_DrawString(x - tw - 6, my + (lh - s->fs) / 2, num, s->color, s->fs);
            } else {
                int rr = s->fs / 6 + 1, cxm = x - s->fs * 7 / 10, cym = my + lh / 2;
                if (s->list == 4) Alu_DrawRect(cxm - rr, cym - rr, rr * 2, rr * 2, s->color);
                else if (s->list == 3) ah_ring_rr(cxm - rr, cym - rr, rr * 2 + 1, rr * 2 + 1, rr, 1, s->color);
                else ah_fill_rr(cxm - rr, cym - rr, rr * 2 + 1, rr * 2 + 1, rr, s->color);
            }
        }
        if (ah_replaced(n)) ah_paint_replaced(d, n, x + bl + s->pad[3], y + bt + s->pad[0], w - ah_hp(n), h - ah_vp(n), op);
    }
    int clip = s->overflow != 0;
    if (clip) { Alu_PushClip(x + bl, y + bt, w - bl - br, h - bt - bb); oy -= n->scroll; }
    if (n->nfrags) ah_paint_frags(d, n, ox, oy, op);
    for (AhNode* c = n->first; c; c = c->next) if (!(c->type == AH_ELEM && c->st.position)) ah_paint(d, c, ox, oy, op);
    for (AhNode* c = n->first; c; c = c->next) if (c->type == AH_ELEM && c->st.position) ah_paint(d, c, ox, oy, op);
    if (clip) {
        oy += n->scroll;
        Alu_PopClip();
        int vh = h - bt - bb;
        if (s->overflow == 2 && n->scroll_h > vh - s->pad[0] - s->pad[2] && vh > 20) {
            int total = n->scroll_h + s->pad[0] + s->pad[2];
            int th = vh * vh / total; if (th < 20) th = 20;
            int mx = total - vh; if (mx < 1) mx = 1;
            int ty = y + bt + (vh - th) * n->scroll / mx;
            ah_fill_rr(x + w - br - 7, ty + 2, 5, th - 4, 2, 0x80808080);
        }
    }
}

/* ════════════════════════════ 마우스 판정 ════════════════════════════ */
static AhNode* ah_hit(AluDoc* d, AhNode* n, int mx, int my, int ox, int oy) {
    if (n->type == AH_TEXT) {
        for (int i = n->nfrags - 1; i >= 0; i--) { AhFrag* f = &n->frags[i]; if (mx >= f->x + ox && mx < f->x + ox + f->w && my >= f->y + oy && my < f->y + oy + f->h) return f->node; }
        return 0;
    }
    AhStyle* s = &n->st;
    if (s->display == D_NONE) return 0;
    ox += n->rx; oy += n->ry;
    int x = n->bx + ox, y = n->by + oy;
    int in = mx >= x && mx < x + n->bw && my >= y && my < y + n->bh;
    if (s->overflow && !in) return 0;
    int coy = s->overflow ? oy - n->scroll : oy;
    AhNode* r;
    for (AhNode* c = n->last; c; c = c->prev) if (c->type == AH_ELEM && c->st.position) { r = ah_hit(d, c, mx, my, ox, coy); if (r) return r; }
    for (AhNode* c = n->last; c; c = c->prev) if (!(c->type == AH_ELEM && c->st.position)) { r = ah_hit(d, c, mx, my, ox, coy); if (r) return r; }
    for (int i = n->nfrags - 1; i >= 0; i--) { AhFrag* f = &n->frags[i]; if (mx >= f->x + ox && mx < f->x + ox + f->w && my >= f->y + coy && my < f->y + coy + f->h) return f->node; }
    if (in && !s->visibility) return n;
    return 0;
}

static AhNode* ah_scrollable(AhNode* n) {
    for (AhNode* a = n; a; a = a->parent)
        if (a->type == AH_ELEM && a->st.overflow == 2 && a->scroll_h > a->bh - ah_vp(a)) return a;
    return 0;
}
static AhNode* ah_by_id(AhNode* n, const char* id) {
    if (n->type == AH_ELEM && n->id && ah_eq(n->id, id)) return n;
    for (AhNode* c = n->first; c; c = c->next) { AhNode* r = ah_by_id(c, id); if (r) return r; }
    return 0;
}

/* ════════════════════════════ 기본 스타일 ════════════════════════════ */
static const char* ah_ua_css =
    "html,body,div,p,h1,h2,h3,h4,h5,h6,ul,ol,menu,header,footer,nav,section,article,aside,main,form,blockquote,pre,hr,"
    "figure,figcaption,address,details,summary,fieldset,legend,dl,dt,dd,center,hgroup,search,dialog{display:block}"
    "head,title,style,script,meta,link,template,noscript,base,datalist,option,param{display:none}"
    "li{display:list-item}"
    "table{display:table} tr{display:table-row} td,th{display:table-cell;padding:2px 4px}"
    "thead,tbody,tfoot{display:table-row-group}"
    "body{margin:8px}"
    "h1{font-size:2em;font-weight:bold;margin:.67em 0} h2{font-size:1.5em;font-weight:bold;margin:.83em 0}"
    "h3{font-size:1.17em;font-weight:bold;margin:1em 0} h4{font-weight:bold;margin:1.33em 0}"
    "h5{font-size:.83em;font-weight:bold;margin:1.67em 0} h6{font-size:.67em;font-weight:bold;margin:2.33em 0}"
    "p,ul,ol,menu,dl,blockquote,figure,pre,fieldset{margin:1em 0} dd{margin-left:40px}"
    "ul,ol,menu{padding-left:40px} ul,menu{list-style-type:disc} ol{list-style-type:decimal} ul ul{list-style-type:circle;margin:0} ol ol,ul ol,ol ul{margin:0}"
    "b,strong,th{font-weight:bold} i,em,cite,var,dfn{font-style:italic} u,ins{text-decoration:underline} s,del,strike{text-decoration:line-through}"
    "a{color:#1a0dab;text-decoration:underline}"
    "pre,xmp,listing{white-space:pre} code,kbd,samp,tt{background:#f2f2f2}"
    "mark{background:#ffeb3b} small,sub,sup{font-size:.83em} big{font-size:1.2em}"
    "hr{border-top:1px solid #aaa;margin:8px 0}"
    "blockquote{margin:1em 40px} center{text-align:center} th{text-align:center}"
    "fieldset{border:2px solid #ccc;padding:6px 10px}"
    "button,input,textarea,select,img,canvas,video,iframe{display:inline-block}"
    "button{padding:4px 12px;border:1px solid #999;background:#efefef;border-radius:4px;text-align:center}"
    "input,textarea,select{border:1px solid #999;padding:3px 4px;background:#fff}"
    "input[type=submit],input[type=button],input[type=reset]{background:#efefef;border-radius:4px;padding:4px 12px}"
    "input[type=checkbox],input[type=radio]{padding:0;margin:3px 4px;border-radius:3px}"
    "input[type=radio]{border-radius:50%}"
    "textarea{white-space:pre-wrap}";

/* ════════════════════════════ 공개 함수 ════════════════════════════ */
static void ah_collect_styles(AluDoc* d, AhNode* n) {
    for (AhNode* c = n->first; c; c = c->next) {
        if (c->type != AH_ELEM) continue;
        if (ah_eq(c->tag, "style") && c->first && c->first->type == AH_TEXT) ah_css(d, c->first->text);
        else if (ah_eq(c->tag, "link")) {
            const char* rel = ah_attr(c, "rel"); const char* href = ah_attr(c, "href");
            if (rel && href && ah_ieq(rel, "stylesheet")) {
                char path[256]; ah_resolve(d, href, path);
                int len = 0; char* css = Alu_FileReadAll(path, &len);
                if (css) { ah_css(d, css); efi_free(css); }
            }
        }
        else if (ah_eq(c->tag, "title") && !d->title[0] && c->first && c->first->type == AH_TEXT) {
            const char* t = c->first->text; int k = 0, sp = 1;
            while (*t && k < 127) { if (ah_sp((u8)*t)) { if (!sp) d->title[k++] = ' '; sp = 1; } else { d->title[k++] = *t; sp = 0; } t++; }
            while (k > 0 && d->title[k - 1] == ' ') k--;
            d->title[k] = 0;
        }
        ah_collect_styles(d, c);
    }
}

AluDoc* AluHTML_LoadString(const char* html, const char* base_dir) {
    AluDoc* d = (AluDoc*)efi_malloc(sizeof(AluDoc));
    if (!d) return 0;
    memset(d, 0, sizeof(AluDoc));
    ah_cpy(d->base, base_dir && base_dir[0] ? base_dir : "\\", 256);
    d->root_fs = 16; d->dirty = 1; d->scroll_to = -1;
    ah_css(d, ah_ua_css);
    ah_parse(d, html ? html : "");
    ah_collect_styles(d, d->root);
    return d;
}

AluDoc* AluHTML_LoadFile(const char* path) {
    char base[256]; ah_cpy(base, path, 256);
    int l = ah_len(base); while (l > 0 && base[l - 1] != '\\' && base[l - 1] != '/') l--;
    if (l > 1) l--;
    base[l] = 0; if (!base[0]) ah_cpy(base, "\\", 256);
    int len = 0; char* buf = Alu_FileReadAll(path, &len);
    if (!buf) {
        char err[512];
        ah_cpy(err, "<title>열 수 없음</title><body style='font-family:sans-serif;padding:20px'>"
                    "<h2 style='color:#c62828'>파일을 열 수 없어요</h2><p>", 512);
        ah_cat(err, path, 512);
        ah_cat(err, ah_iprefix(path, "http") ? "</p><p>인터넷 연결은 아직 지원하지 않아요.</p>" : "</p>", 512);
        return AluHTML_LoadString(err, base);
    }
    AluDoc* d = AluHTML_LoadString(buf, base);
    efi_free(buf);
    return d;
}

void AluHTML_Free(AluDoc* d) {
    if (!d) return;
    for (AhImg* im = d->imgs; im; im = im->next) if (im->px) efi_free(im->px);
    ah_arena_free(&d->lmem);
    ah_arena_free(&d->mem);
    efi_free(d);
}

const char* AluHTML_Title(AluDoc* d) { return d ? d->title : ""; }

int AluHTML_TakeLink(AluDoc* d, char* out, int max) {
    if (!d || !d->has_link) return 0;
    ah_cpy(out, d->link, max); d->has_link = 0; return 1;
}
int AluHTML_TakeScrollTo(AluDoc* d) { if (!d) return -1; int y = d->scroll_to; d->scroll_to = -1; return y; }
int AluHTML_WantsWheel(AluDoc* d) { return d && d->hover && ah_scrollable(d->hover) != 0; }

int AluHTML_Render(AluDoc* d, int x, int y, int w, int h, int interactive) {
    if (!d) return 0;
    if (w != d->vw || h != d->vh) { d->vw = w; d->vh = h; d->dirty = 1; }
    d->ox = x; d->oy = y;

    if (interactive && !d->dirty) {
        int cx0, cy0, cx1, cy1; Alu_GetClip(&cx0, &cy0, &cx1, &cy1);
        int mx = (int)AluMouseX, my = (int)AluMouseY;
        int inside = Alu_WindowHovered() && mx >= cx0 && mx < cx1 && my >= cy0 && my < cy1;
        AhNode* hn = inside ? ah_hit(d, d->root, mx, my, x, y) : 0;
        if (hn != d->hover) { d->hover = hn; if (d->uses_hover) d->dirty = 1; }
        if (d->uses_hover && AluMouseDown != d->prev_down) d->dirty = 1;
        d->prev_down = AluMouseDown;
        if (hn && AluMouseClick) {
            AhNode* a = hn;
            while (a && !(a->type == AH_ELEM && ah_eq(a->tag, "a") && ah_attr(a, "href"))) a = a->parent;
            if (a) {
                const char* href = ah_attr(a, "href");
                if (href[0] == '#') { AhNode* t = href[1] ? ah_by_id(d->root, href + 1) : 0; d->scroll_to = t ? t->by : 0; }
                else { ah_resolve(d, href, d->link); d->has_link = 1; }
                AluMouseClick = 0;
            }
            if (d->focus != hn) { d->focus = hn; if (d->uses_hover) d->dirty = 1; }
        }
        if (hn && AluMouseScroll) {
            AhNode* sc = ah_scrollable(hn);
            if (sc) {
#ifdef ALU_SCROLL_INVERT
                sc->scroll += AluMouseScroll > 0 ? 40 : -40;
#else
                sc->scroll += AluMouseScroll > 0 ? -40 : 40;
#endif
                int mxs = sc->scroll_h - (sc->bh - ah_vp(sc)); if (mxs < 0) mxs = 0;
                if (sc->scroll > mxs) sc->scroll = mxs; if (sc->scroll < 0) sc->scroll = 0;
            }
        }
    }
    if (d->dirty) ah_relayout(d);

    u32 bg = 0xFFFFFFFF;
    AhNode* html = 0; AhNode* body = 0;
    for (AhNode* c = d->root->first; c; c = c->next) if (c->type == AH_ELEM && ah_eq(c->tag, "html")) html = c;
    for (AhNode* c = html ? html->first : d->root->first; c; c = c->next) if (c->type == AH_ELEM && ah_eq(c->tag, "body")) body = c;
    if (html && (html->st.bg >> 24)) bg = html->st.bg; else if (body && (body->st.bg >> 24)) bg = body->st.bg;
    if ((bg >> 24) != 255) bg |= 0xFF000000;
    Alu_DrawRect(x, y, w, d->content_h > h ? d->content_h : h, bg);
    ah_paint(d, d->root, x, y, 255);
    return d->content_h;
}

/* ════════════════════════════ 뷰어 창 ════════════════════════════ */
#ifndef ALUHTML_NO_VIEWER
static AluDoc* g_hv_doc = 0;
static char g_hv_loaded[256];
static char g_hv_hist[16][256];
static int g_hv_nh = 0;

void Alu_HTMLViewer(int x, int y, int w, int h) {
    if (!Alu_HTML_Open) return;
    if (!g_hv_doc || !ah_eq(g_hv_loaded, Alu_HTML_Path)) {
        if (g_hv_doc) AluHTML_Free(g_hv_doc);
        g_hv_doc = AluHTML_LoadFile(Alu_HTML_Path);
        ah_cpy(g_hv_loaded, Alu_HTML_Path, 256);
        Alu_WindowSetScroll("##html", 0);
    }
    Alu_WindowOpen("##html");
    const char* title = AluHTML_Title(g_hv_doc);
    if (!title || !title[0]) title = Alu_HTML_Path;
    int saved = AluMouseScroll, nested = AluHTML_WantsWheel(g_hv_doc);
    if (nested) AluMouseScroll = 0;
    int shown = Alu_WindowEx("##html", title, x, y, w, h);
    if (nested) AluMouseScroll = saved;
    if (!shown) { if (!Alu_WindowIsOpen("##html")) Alu_HTML_Open = 0; return; }

    AluHTML_Render(g_hv_doc, AluWinX - 10, AluWinY - 10, AluWinW + 20, AluWinH + 20, 1);
    int focused = Alu_WindowFocused();
    Alu_WindowEnd();

    char nav[256];
    if (AluHTML_TakeLink(g_hv_doc, nav, 256)) {
        if (g_hv_nh >= 16) { for (int i = 0; i < 15; i++) ah_cpy(g_hv_hist[i], g_hv_hist[i + 1], 256); g_hv_nh = 15; }
        ah_cpy(g_hv_hist[g_hv_nh++], Alu_HTML_Path, 256);
        ah_cpy(Alu_HTML_Path, nav, 256);
    }
    int st = AluHTML_TakeScrollTo(g_hv_doc);
    if (st >= 0) Alu_WindowSetScroll("##html", st);
    if (focused && AluKeyboardChar == 0x08 && g_hv_nh > 0) { g_hv_nh--; ah_cpy(Alu_HTML_Path, g_hv_hist[g_hv_nh], 256); }   /* 백스페이스 = 뒤로 */
    if (focused && AluKeyboardScanCode == 0x0F) g_hv_loaded[0] = 0;                                                            /* F5 = 새로고침 */
}
#endif

#endif /* ALUHTML_IMPLEMENTATION */
#endif /* ALUHTML_H */
