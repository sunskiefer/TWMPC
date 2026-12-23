/* TWMPC's ten pages, drawn in software (1280 x 628, 32 bit) and touched directly. What is drawn, and how, follows TRAUNWERK's
 * own editor (upstream/Source/PluginEditor.cpp, LookAndFeel.cpp: Christoph Campregher, trockenmoos), spread over the pages, with
 * raised tiles. Only what changed is drawn again. The knobs' touch, focus, data wheel and Q-Links are MPC's own (invisible
 * controls in the skin at the same places). AGPL-3.0, L'Cronx. */
#include "inst.h"
#include <sys/stat.h>
#include <cmath>
#include <algorithm>
#include <functional>
#include <unordered_map>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#include "../third_party/stb/stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../third_party/stb/stb_truetype.h"
#include "layout_gen.h"
using namespace tw;

// ================================================================ colours (twc:: of the original)
static const uint32_t cBg = 0x0a0d08, cPanel = 0x11150e, cLine = 0x2a3323, cText = 0xd9e3c8, cDim = 0x7d8a6b, cAcc = 0xb9d94a, cSand = 0xc9b47c, cHumus = 0xa0703e, cLichen = 0x6f8f3a;
static const float TAU = 6.28318530718f, PI = 3.14159265359f;
static uint32_t mixc (uint32_t a, uint32_t b, float t) { t = std::min (1.0f, std::max (0.0f, t)); uint32_t o = 0; for (int s = 0; s < 24; s += 8) { const float x = (float) (a >> s & 255), y = (float) (b >> s & 255); o |= (uint32_t) (x + (y - x) * t + .5f) << s; } return o; }

// ================================================================ the canvas
static std::vector<uint32_t> px, mossBg;
struct Clip { int x0, y0, x1, y1; }; static Clip K { 0, 0, PAGE_W, PAGE_H };
static inline void bl (uint32_t& d, uint32_t c, int a)   // a 0..256
{
    if (a <= 0) return; if (a >= 256) { d = c; return; }
    const uint32_t rb = d & 0xff00ff, g = d & 0xff00;
    d = ((rb + (((c & 0xff00ff) - rb) * (uint32_t) a >> 8)) & 0xff00ff) | ((g + (((c & 0xff00) - g) * (uint32_t) a >> 8)) & 0xff00);
}
static inline int A (float a) { return a <= 0 ? 0 : a >= 1 ? 256 : (int) (a * 256.0f); }
static bool hits (float x, float y, float w, float h) { return x < K.x1 && y < K.y1 && x + w > K.x0 && y + h > K.y0; }
static void fillR (float fx, float fy, float fw, float fh, uint32_t c, float a = 1)
{
    const int x0 = std::max (K.x0, (int) std::lround (fx)), y0 = std::max (K.y0, (int) std::lround (fy)), x1 = std::min (K.x1, (int) std::lround (fx + fw)), y1 = std::min (K.y1, (int) std::lround (fy + fh)), q = A (a);
    for (int y = y0; y < y1; ++y) { uint32_t* d = &px[(size_t) y * PAGE_W]; if (q >= 256) for (int x = x0; x < x1; ++x) d[x] = c; else for (int x = x0; x < x1; ++x) bl (d[x], c, q); }
}
/* a rounded box, filled (t 0) or outlined t wide */
static void rbox (float x, float y, float w, float h, float r, uint32_t c, float a = 1, float t = 0)
{
    if (! hits (x - 1, y - 1, w + 2, h + 2)) return;
    const float cx = x + w / 2, cy = y + h / 2, hx = w / 2 - r, hy = h / 2 - r;
    const int x0 = std::max (K.x0, (int) x - 1), x1 = std::min (K.x1, (int) (x + w) + 2), y0 = std::max (K.y0, (int) y - 1), y1 = std::min (K.y1, (int) (y + h) + 2);
    for (int j = y0; j < y1; ++j)
    {
        const float dy = std::abs ((float) j + .5f - cy) - hy; uint32_t* d = &px[(size_t) j * PAGE_W];
        for (int i = x0; i < x1; ++i)
        {
            const float dx = std::abs ((float) i + .5f - cx) - hx;
            if (t > 0 && dx < -t - 2 && dy < -t - 2) { const int far = (int) (cx + hx - t - 2); if (i < far) { i = std::max (i, far - 1); } continue; }
            const float ox = std::max (dx, 0.0f), oy = std::max (dy, 0.0f); const float dist = (ox > 0 && oy > 0 ? std::sqrt (ox * ox + oy * oy) : std::max (dx, dy)) - r;
            float cov = .5f - dist; if (t > 0) cov = std::min (cov, .5f + dist + t); if (cov > 0) bl (d[i], c, A (std::min (1.0f, cov) * a));
        }
    }
}
static void disc (float x, float y, float r, uint32_t c, float a = 1)
{
    if (! hits (x - r - 1, y - r - 1, 2 * r + 2, 2 * r + 2)) return;
    const int x0 = std::max (K.x0, (int) (x - r - 1)), x1 = std::min (K.x1, (int) (x + r + 2)), y0 = std::max (K.y0, (int) (y - r - 1)), y1 = std::min (K.y1, (int) (y + r + 2)); const float in = (r - 1) * (r - 1), out = (r + 1) * (r + 1);
    for (int j = y0; j < y1; ++j) { const float dy = (float) j + .5f - y; uint32_t* d = &px[(size_t) j * PAGE_W]; for (int i = x0; i < x1; ++i) { const float dx = (float) i + .5f - x, q = dx * dx + dy * dy; if (q >= out) continue; bl (d[i], c, A (r > 1 && q <= in ? a : std::min (1.0f, std::max (0.0f, r + .5f - std::sqrt (q))) * a)); } }
}
/* a ring, or the part of it from angle a0 to a1 (0 = up, clockwise) */
static void ring (float x, float y, float r, float t, uint32_t c, float a = 1, float a0 = 0, float a1 = 7)
{
    const float R = r + t / 2 + 1; if (! hits (x - R, y - R, 2 * R, 2 * R)) return;
    const int x0 = std::max (K.x0, (int) (x - R)), x1 = std::min (K.x1, (int) (x + R) + 1), y0 = std::max (K.y0, (int) (y - R)), y1 = std::min (K.y1, (int) (y + R) + 1);
    const float lo = std::max (0.0f, r - t / 2 - 1), lo2 = lo * lo, hi2 = R * R; const bool part = a1 - a0 < TAU;
    for (int j = y0; j < y1; ++j)
    {
        const float dy = (float) j + .5f - y; uint32_t* d = &px[(size_t) j * PAGE_W];
        for (int i = x0; i < x1; ++i)
        {
            const float dx = (float) i + .5f - x, q = dx * dx + dy * dy;
            if (q > hi2) continue; if (q < lo2) { const float s = std::sqrt (std::max (0.0f, lo2 - dy * dy)); const int nx = (int) (x + s - 1); if (nx > i) i = std::min (nx, x1); continue; }
            const float cov = std::min (1.0f, t / 2 + .5f - std::abs (std::sqrt (q) - r)); if (cov <= 0) continue;
            if (part) { float g = std::atan2 (dx, -dy); while (g < a0) g += TAU; if (g > a1) continue; }
            bl (d[i], c, A (cov * a));
        }
    }
}
static void line (float xa, float ya, float xb, float yb, uint32_t c, float t, float a = 1)
{
    const float m = t / 2 + 1; if (! hits (std::min (xa, xb) - m, std::min (ya, yb) - m, std::abs (xa - xb) + 2 * m, std::abs (ya - yb) + 2 * m)) return;
    const float dx = xb - xa, dy = yb - ya, L2 = std::max (1e-6f, dx * dx + dy * dy), L = std::sqrt (L2); const int y0 = std::max (K.y0, (int) (std::min (ya, yb) - m)), y1 = std::min (K.y1, (int) (std::max (ya, yb) + m) + 1);
    for (int j = y0; j < y1; ++j)
    {
        const float Y = (float) j + .5f; float xl, xr;
        if (std::abs (dy) < 1e-3f) { xl = std::min (xa, xb) - m; xr = std::max (xa, xb) + m; }
        else { const float cx = xa + dx * (Y - ya) / dy, half = m * L / std::abs (dy); xl = std::max (std::min (xa, xb) - m, cx - half); xr = std::min (std::max (xa, xb) + m, cx + half); }
        uint32_t* d = &px[(size_t) j * PAGE_W];
        for (int i = std::max (K.x0, (int) xl); i < std::min (K.x1, (int) xr + 1); ++i)
        {
            const float X = (float) i + .5f, u = std::min (1.0f, std::max (0.0f, ((X - xa) * dx + (Y - ya) * dy) / L2)), ex = X - xa - u * dx, ey = Y - ya - u * dy;
            const float cov = t / 2 + .5f - std::sqrt (ex * ex + ey * ey); if (cov > 0) bl (d[i], c, A (std::min (1.0f, cov) * a));
        }
    }
}

// ================================================================ text
static stbtt_fontinfo fnt; static std::string fontData; static bool fontOk = false;
struct Glyph { int w = 0, h = 0, xo = 0, yo = 0; float adv = 0; uint8_t* bm = nullptr; };
static std::unordered_map<uint64_t, Glyph> glyphs;
static const Glyph& glyph (int cp, float z)
{
    const uint64_t k = (uint64_t) cp << 16 | (uint64_t) (z * 10); auto it = glyphs.find (k); if (it != glyphs.end()) return it->second;
    Glyph g; const float s = stbtt_ScaleForMappingEmToPixels (&fnt, z); int adv, lsb; stbtt_GetCodepointHMetrics (&fnt, cp, &adv, &lsb); g.adv = (float) adv * s; g.bm = stbtt_GetCodepointBitmap (&fnt, s, s, cp, &g.w, &g.h, &g.xo, &g.yo); return glyphs[k] = g;
}
static int nextCp (const char*& s) { const auto c = (uint8_t) *s++; if (c < 0x80) return c; int n = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : 1, v = c & (0x3f >> n); while (n-- && (*s & 0xc0) == 0x80) v = v << 6 | (*s++ & 0x3f); return v; }
static float textW (const std::string& s, float z, float tr) { if (! fontOk) return 0; float w = 0; const char* p = s.c_str(); while (*p) w += glyph (nextCp (p), z).adv + z * tr; return w; }
enum { LEFT, MID, RIGHT };
/* y is the middle of the letters, as in the mock-up */
static void text (const std::string& s, float x, float y, float z, uint32_t c, int al = LEFT, float tr = .06f, float a = 1, float maxW = 0)
{
    if (! fontOk || s.empty()) return; std::string t = s; float w = textW (t, z, tr);
    if (maxW > 0 && w > maxW) { while (t.size() > 1 && textW (t + "…", z, tr) > maxW) { do t.pop_back(); while (! t.empty() && ((uint8_t) t.back() & 0xc0) == 0x80); if (! t.empty() && (uint8_t) t.back() >= 0xc0) t.pop_back(); } t += "…"; w = textW (t, z, tr); }
    if (al == MID) x -= (w - z * tr) / 2; else if (al == RIGHT) x -= w - z * tr;
    const float base = std::round (y + z * .345f); if (! hits (x - 2, base - z, w + 4, z * 1.4f)) return;
    const char* p = t.c_str();
    while (*p)
    {
        const Glyph& g = glyph (nextCp (p), z); const int gx = (int) std::lround (x) + g.xo, gy = (int) base + g.yo;
        for (int j = std::max (0, K.y0 - gy); j < g.h && gy + j < K.y1; ++j) for (int i = std::max (0, K.x0 - gx); i < g.w && gx + i < K.x1; ++i) if (const int v = g.bm[j * g.w + i]) bl (px[(size_t) (gy + j) * PAGE_W + (size_t) (gx + i)], c, A ((float) v / 255.0f * a));
        x += g.adv + z * tr;
    }
}

// ================================================================ art: nine-part tiles and the knob
struct Img { int w = 0, h = 0; std::vector<uint8_t> d; }; static std::map<std::string, Img> img;
static void loadImg (const std::string& dir, const char* n) { int w, h, c; const std::string p = dir + "/art/" + n + ".png"; if (auto* d = stbi_load (p.c_str(), &w, &h, &c, 4)) { Img i; i.w = w; i.h = h; i.d.assign (d, d + (size_t) w * h * 4); stbi_image_free (d); img[n] = std::move (i); } else tw_log ("art missing: %s", p.c_str()); }
struct Tile { int w, h; std::vector<uint32_t> p; }; static std::unordered_map<std::string, Tile> tiles;
static const int TM = 28, TC = 20;
static void nine (const char* n, float fx, float fy, float fw, float fh)
{
    const int x = (int) std::lround (fx), y = (int) std::lround (fy), w = (int) std::lround (fw), h = (int) std::lround (fh); if (w < 4 || h < 4 || ! hits ((float) x - TM, (float) y - TM, (float) w + 2 * TM, (float) h + 2 * TM)) return;
    char key[48]; snprintf (key, sizeof key, "%s%dx%d", n, w, h); auto it = tiles.find (key);
    if (it == tiles.end())
    {
        const auto& s = img[n]; if (s.w == 0) return; Tile t; t.w = w + 2 * TM; t.h = h + 2 * TM; t.p.resize ((size_t) t.w * t.h);
        auto src = [] (int v, int size, int full) { const int c = TM + std::min (TC, size / 2); return v < c ? v : v >= size + 2 * TM - c ? full - (size + 2 * TM - v) : c + (v - c) % std::max (1, full - 2 * c); };
        for (int j = 0; j < t.h; ++j) for (int i = 0; i < t.w; ++i) { const uint8_t* q = &s.d[((size_t) src (j, h, s.h) * (size_t) s.w + (size_t) src (i, w, s.w)) * 4]; t.p[(size_t) j * t.w + i] = (uint32_t) q[3] << 24 | (uint32_t) q[0] << 16 | (uint32_t) q[1] << 8 | q[2]; }
        it = tiles.emplace (key, std::move (t)).first;
    }
    const Tile& t = it->second; const int x0 = std::max (K.x0, x - TM), x1 = std::min (K.x1, x - TM + t.w), y0 = std::max (K.y0, y - TM), y1 = std::min (K.y1, y - TM + t.h);
    for (int j = y0; j < y1; ++j) { const uint32_t* q = &t.p[(size_t) (j - y + TM) * t.w]; uint32_t* d = &px[(size_t) j * PAGE_W]; for (int i = x0; i < x1; ++i) { const uint32_t v = q[i - x + TM], a = v >> 24; if (a) bl (d[i], v & 0xffffff, (int) (a + (a >> 7))); } }
}
/* TRAUNWERK's own knob, from upstream/Source/LookAndFeel.cpp (drawRotarySlider): ring, value arc, 26 spore dots, bright point.
 * Same dots as his: they come from the knob's German name. k: this knob's size against his (radius 24) */
static const char* hisName (const std::string& l)
{
    static const char* const m[][2] { { "THRESHOLD", "SCHWELLE" }, { "AMOUNT", "MENGE" }, { "COMPOST", "KOMPOST" }, { "RECOVERY", "ERHOLUNG" }, { "STUTTER", "STOTTERN" }, { "SHUFFLE", "UMSCHICHTEN" }, { "FRAY", "ZERFASERN" } };
    for (auto& q : m) if (l == q[0]) return q[1]; return l.c_str();
}
static void knob (const std::string& l, float x, float y, float R, float n)
{
    const float a0 = PI * 1.2f, span = PI * 1.6f, a1 = a0 + n * span, k = R / 24;
    ring (x, y, R, std::max (2.0f, k * .8f), cLine); if (n > .001f) ring (x, y, R, 1.6f * k, cAcc, .85f, a0, a1);
    juce::Random rng ((int) (juce::String (hisName (l)).hashCode() ^ 0x5eed));
    for (int i = 0; i < 26; ++i)
    {
        const float t = rng.nextFloat(), a = a0 + t * span, rr = R * (.35f + rng.nextFloat() * .55f), al = (t <= n ? .55f : .10f) * (.4f + rng.nextFloat() * .6f);
        disc (x + std::sin (a) * rr, y - std::cos (a) * rr, k, cAcc, al);
    }
    disc (x + std::sin (a1) * R, y - std::cos (a1) * R, 2.5f * k, cAcc);
}
/* his flat panel: fill and a thin line */
static void flat (float x, float y, float w, float h, uint32_t c, float rad = 5) { rbox (x, y, w, h, rad, c); rbox (x, y, w, h, rad, cLine, 1, 2); }

// ================================================================ the pages
enum Type { T_panel, T_text, T_tile, T_knob, T_voices, T_grid, T_cloud, T_warn, T_net, T_ring, T_wear, T_groove, T_trail, T_warp, T_slider };
struct Item { std::string id; Type t; float x, y, w, h; std::string l, sub; float z = 0, tr = -1; int al = 0; int prm = -1; /* original parameter index; 1000 + p: the selected voice's */ uint64_t sig = 0; };
static std::vector<Item> P[NPAGES]; static bool built = false;
static int origIndex (Inst& s, const char* id) { for (int i = 0; i < kOrig; ++i) if (s.proc.apvts.idAt (i) == id) return i; return -1; }
static int iFeed, iPlay, iBpm, iDiv, iTgt, iTf, iKomp;
static void build (Inst& s)
{
    if (built) return; built = true;
    px.assign ((size_t) PAGE_W * PAGE_H, cBg); mossBg = px;
    { FILE* f = fopen ((s.dir + "/fonts/LiberationSans-Regular.ttf").c_str(), "rb"); if (f) { char b[65536]; size_t n; while ((n = fread (b, 1, sizeof b, f)) > 0) fontData.append (b, n); fclose (f); fontOk = stbtt_InitFont (&fnt, (const unsigned char*) fontData.data(), 0) != 0; } if (! fontOk) tw_log ("font missing"); }
    for (auto* n : { "under", "glow", "off", "beat", "soft", "hit", "lamp", "sand" }) loadImg (s.dir, n);
    std::swap (px, mossBg); juce::Random r (1234); for (int i = 0; i < 900; ++i) { const float a = .015f + r.nextFloat() * .03f, x = r.nextFloat() * PAGE_W, y = r.nextFloat() * PAGE_H; disc (x, y, 1, cAcc, a); } std::swap (px, mossBg);
    for (int i = 0; i < (int) (sizeof kItems / sizeof kItems[0]); ++i)
    {
        const auto& g = kItems[i]; Item it; it.id = g.id; it.t = (Type) g.type; it.x = g.x; it.y = g.y; it.w = g.w; it.h = g.h; it.l = g.label; it.sub = g.sub; it.z = g.size; it.tr = g.track; it.al = g.align;
        if (g.prm[0] == '*') { for (int p = 0; p < numVoiceParams; ++p) if (! strcmp (voiceSpecs[p].id, g.prm + 1)) it.prm = 1000 + p; } else if (g.prm[0]) it.prm = origIndex (s, g.prm);
        P[g.page].push_back (it);
    }
    // your own places for the parts the plugin draws (kept by updates): user/layout.txt, else layout.txt
    for (const char* n : { "/layout.txt", "/user/layout.txt" }) if (FILE* f = fopen ((s.dir + n).c_str(), "r"))
    {
        char b[256], id[64]; int pg = -1; float x, y, w, h;
        while (fgets (b, sizeof b, f)) { if (b[0] == '[') { b[strcspn (b, "]")] = 0; pg = -1; for (int k = 0; k < NPAGES; ++k) if (! strcmp (b + 1, kPages[k])) pg = k; } else if (pg >= 0 && sscanf (b, "%63s %f,%f,%f,%f", id, &x, &y, &w, &h) == 5) for (auto& i : P[pg]) if (i.id == id && w >= 20 && h >= 20) { i.x = x; i.y = y; i.w = w; i.h = h; } }
        fclose (f);
    }
    iFeed = origIndex (s, "feed"); iPlay = origIndex (s, "play"); iBpm = origIndex (s, "bpm"); iDiv = origIndex (s, "myzelDiv"); iTgt = origIndex (s, "rndTarget"); iTf = origIndex (s, "tfOn"); iKomp = origIndex (s, "kompost");
}

// ---------------------------------------------------------------- what the screen remembers
enum Tool { STEP, ACCENT, LENGTH, CLEAR }; static int tool = STEP; static bool cut = false;
static Inst* cur = nullptr; static int curPage = -1; static double tNow = 0;
static float flash[8]; static int node = -1; static float avFlash = 0, raFlash = 0; static int avSeen = 0, raSeen = 0;
struct Dot { float x, y, r, a; bool c; }; static std::vector<Dot> dots; static size_t dotsDrawn = 0; static bool cloudClear = true;
struct Spore { int a, b; double t; }; static std::vector<Spore> spores;
static std::vector<float> profile; static const DrumSource* profSrc = nullptr; static SourcePtr profKeep;
static const char* const VN[8] { "KICK", "SNARE", "CLAP", "HAT", "OPEN", "TOM", "WOOD", "BELL" }; static const char* const SN[8] { "KCK", "SNR", "CLP", "HAT", "OPN", "TOM", "WOD", "BEL" };
static const Item* pressed = nullptr; static int brPress = -1;
static std::vector<tw_rect> dirty;
static void dirt (float x, float y, float w, float h)
{
    int x0 = std::max (0, (int) std::floor (x) - 1), y0 = std::max (0, (int) std::floor (y) - 1), x1 = std::min (PAGE_W, (int) std::ceil (x + w) + 1), y1 = std::min (PAGE_H, (int) std::ceil (y + h) + 1); if (x1 <= x0 || y1 <= y0) return;
    for (auto& d : dirty) { const int ux0 = std::min (x0, d.x), uy0 = std::min (y0, d.y), ux1 = std::max (x1, d.x + d.w), uy1 = std::max (y1, d.y + d.h); if ((long) (ux1 - ux0) * (uy1 - uy0) <= ((long) (x1 - x0) * (y1 - y0) + (long) d.w * d.h) * 11 / 10) { d = { ux0, uy0, ux1 - ux0, uy1 - uy0 }; return; } }
    dirty.push_back ({ x0, y0, x1 - x0, y1 - y0 });
}
static inline uint64_t mixh (uint64_t h, uint64_t v) { return (h ^ v) * 0x100000001b3ull + 0x9e3779b97f4a7c15ull; }
static uint64_t hs (uint64_t h, const std::string& s) { for (char c : s) h = mixh (h, (uint8_t) c); return h; }
static int prmOf (Inst& s, const Item& i) { return i.prm >= 1000 ? s.proc.selectedVoice * (numVoiceParams + 2) + i.prm - 1000 : i.prm; }
static float normOf (Inst& s, int p) { return s.proc.apvts.at (p)->getValue(); }
static float val (Inst& s, int p) { return s.proc.apvts.valueAt (p); }
static std::string upper (std::string s) { for (auto& c : s) c = (char) toupper (c); return s; }
static bool isOn (Inst& s, const Item& i)
{
    const auto& d = i.id;
    if (&i == pressed) return true;
    if (d == "play" || d == "play2") return val (s, iPlay) > .5f || s.proc.isHostPlaying();
    if (d == "tool_step") return tool == STEP; if (d == "tool_accent") return tool == ACCENT; if (d == "tool_length") return tool == LENGTH; if (d == "tool_clear") return tool == CLEAR;
    if (d == "builtin") return s.proc.getVoiceSourceName (s.proc.selectedVoice).isEmpty();
    if (d == "avalanche_go") return avFlash > .5f; if (d == "cut") return cut; if (d == "tf_on") return s.proc.isTraunfallOn();
    if (d.compare (0, 4, "div_") == 0) return (int) val (s, iDiv) == d[4] - '0';
    if (d == "target_pattern") return (int) val (s, iTgt) == 0; if (d == "target_sound") return (int) val (s, iTgt) == 1; if (d == "target_all") return (int) val (s, iTgt) == 2;
    return false;
}
static std::string label (Inst& s, const Item& i)
{
    const auto& d = i.id;
    if (d == "preset") return upper (s.getPresetName());
    if (d == "source") { const auto n = s.proc.getVoiceSourceName (s.proc.selectedVoice); return n.isEmpty() ? "built-in" : n.toStdString(); }
    if (d == "last") return "last avalanche: " + std::to_string (s.proc.getLastAvalanche()) + (s.proc.getLastAvalanche() == 1 ? " topple" : " topples");
    if (d == "hint") return cut ? "tap a node to cut its threads" : node < 0 ? "tap a node, then another" : "tap targets: weak, mid, strong, off";
    if (d == "imprint_name") { const auto n = s.proc.getAbdruckName(); return n.isEmpty() ? "load any recording" : n.toStdString(); }
    if (d == "imprint_info") { const auto n = s.proc.getAbdruckInfo(); return n.isEmpty() ? "takes kit, groove and pattern" : n.toStdString(); }
    if (d == "crumbs") { const int n = s.proc.getTrailSize(); return n ? std::to_string (n) + " crumbs · drag to morph" : "no crumbs yet"; }
    if (d == "host") return s.proc.isHostPlaying() ? "HOST SYNC" : "HOST"; if (d == "bpm_t") return "BPM " + std::to_string (juce::roundToInt (val (s, iBpm)));
    return i.l;
}
static uint32_t textCol (Inst& s, const Item& i)
{
    const auto& d = i.id; if (d == "logo") return cText; if (d == "preset_l") return cAcc; if (d == "last") return mixc (cPanel, cSand, .6f + .4f * avFlash); if (d == "imprint_name") return s.proc.getAbdruckName().isEmpty() ? cDim : cText; if (d == "host") return s.proc.isHostPlaying() ? cAcc : cDim; return cDim;
}
static const float GN = 297, GT = 30;
static int warnLevel (Inst& s) { return juce::jlimit (1, 5, 1 + (int) (s.proc.getSandFill() * 5)); }
static void nodeAt (const Item& i, int v, float& x, float& y) { const float a = TAU * (float) v / 8 - PI / 2, r = std::min (i.w, i.h) / 2 - 44; x = i.x + i.w / 2 + std::cos (a) * r; y = i.y + i.h / 2 + std::sin (a) * r; }
struct Q3 { float p[3][2]; }; static Q3 thread (const Item& i, int a, int b) { Q3 q; nodeAt (i, a, q.p[0][0], q.p[0][1]); nodeAt (i, b, q.p[2][0], q.p[2][1]); const float c[2] { i.x + i.w / 2, i.y + i.h / 2 }, dx = q.p[2][0] - q.p[0][0], dy = q.p[2][1] - q.p[0][1], d = std::max (1.0f, std::sqrt (dx * dx + dy * dy)); for (int k = 0; k < 2; ++k) { const float h = (q.p[0][k] + q.p[2][k]) / 2; q.p[1][k] = h + (c[k] - h) * .45f + (k ? dx : -dy) / d * 26; } return q; }
static void bez (const Q3& q, float t, float* o) { for (int k = 0; k < 2; ++k) o[k] = (1 - t) * (1 - t) * q.p[0][k] + 2 * t * (1 - t) * q.p[1][k] + t * t * q.p[2][k]; }
static float warpX0 (const Item& i) { return i.x + 212; }

// ---------------------------------------------------------------- drawing one part (clipped to K)
static void underTile (float x, float y, float w, float h, bool on) { nine (on ? "glow" : "under", x, y, w, h); }
static void drawUnder (Inst& s, const Item& i)
{
    if (i.t == T_tile) underTile (i.x, i.y, i.w, i.h, isOn (s, i));
    if (i.t == T_voices) for (int v = 0; v < 8; ++v) underTile (i.x + (float) v * i.w / 8 + 3, i.y, i.w / 8 - 6, i.h, v == s.proc.selectedVoice);
    if (i.t == T_grid)
    {
        const float cw = (i.w - GN) / 16, rh = (i.h - GT) / 8, gx = i.x + GN;
        for (int v = 0; v < 8; ++v) { const float y = i.y + GT + (float) v * rh, h = rh - 6; if (! hits (i.x, y - TM, i.w, h + 2 * TM)) continue; underTile (i.x, y, 149, h, v == s.proc.selectedVoice); for (int j = 0; j < 3; ++j) underTile (i.x + 155 + (float) j * 46, y, 41, h, false); for (int c = 0; c < s.proc.getLength (v); ++c) underTile (gx + (float) c * cw, y, cw - 6, h, s.proc.getStep (v, c) == 2); }
    }
}
static void draw (Inst& s, Item& i)
{
    auto& p = s.proc;
    switch (i.t)
    {
    case T_panel: flat (i.x + 2, i.y + 2, i.w - 4, i.h - 4, cPanel); text (i.l, i.x + 20, i.y + 34, 31, cAcc, LEFT, .22f); text (i.sub, i.x + i.w - 20, i.y + 34, 26, cDim, RIGHT, .08f); break;
    case T_text: { const float z = i.z > 0 ? i.z : 28; text (label (s, i), i.al == MID ? i.x + i.w / 2 : i.x, i.y + i.h / 2, z, textCol (s, i), i.al, i.tr >= 0 ? i.tr : .05f, 1, i.w); break; }
    case T_tile: { const bool on = isOn (s, i); nine (on ? "lamp" : "off", i.x, i.y, i.w, i.h); text (label (s, i), i.x + i.w / 2, i.y + i.h / 2 + 1, i.z > 0 ? i.z : 30, on ? cBg : cText, MID, .05f, 1, i.w - 12); break; }
    case T_knob:
    {
        const int q = prmOf (s, i); if (q < 0) break; const float n = normOf (s, q), R = std::min (i.w, i.h - 88) / 2 - 8, x = i.x + i.w / 2, y = i.y + R + 8;
        if (hits (x - R - 14, y - R - 14, 2 * R + 28, 2 * R + 28)) knob (i.l, x, y, R, n);
        text (i.l, x, i.y + i.h - 64, 35.7f, cDim, MID, .03f); text (fmtParam (s, q), x, i.y + i.h - 23, 37.4f, cText, MID, .02f); break;
    }
    case T_voices: for (int v = 0; v < 8; ++v) { const float w = i.w / 8, x = i.x + (float) v * w; const bool on = v == p.selectedVoice; nine (on ? "lamp" : "off", x + 3, i.y, w - 6, i.h); if (! on && flash[v] > .02f) rbox (x + 3, i.y, w - 6, i.h, 8, cAcc, .35f * flash[v]); text (VN[v], x + w / 2, i.y + i.h / 2, 30, on ? cBg : cText, MID, .05f); } break;
    case T_grid:
    {
        const float cw = (i.w - GN) / 16, rh = (i.h - GT) / 8, gx = i.x + GN; const float gr = val (s, origIndex (s, "groove"));
        for (int c = 0; c < 16; ++c) { const float x = gx + ((float) c + .5f) * cw; text (std::to_string (c + 1), x, i.y + 14, 26, c % 4 ? cDim : cText, MID, 0); const float off = p.getGrooveOffset (c) * gr; if (std::abs (off) > .005f) line (x + off * cw, i.y + 24, x + off * cw, i.y + 29, cAcc, 3); }
        for (int v = 0; v < 8; ++v)
        {
            const float y = i.y + GT + (float) v * rh, h = rh - 6; if (! hits (i.x, y, i.w, h)) continue; const bool sel = v == p.selectedVoice;
            nine (sel ? "lamp" : "off", i.x, y, 149, h); if (! sel && flash[v] > .02f) rbox (i.x, y, 149, h, 8, cAcc, .35f * flash[v]);
            text (VN[v], i.x + 8, y + h / 2 - 4, 29, sel ? cBg : cText, LEFT, .03f); const float w = p.engine.getWear (v); fillR (i.x + 8, y + h - 9, 133, 4, cPanel); fillR (i.x + 8, y + h - 9, 133 * w, 4, mixc (cAcc, cHumus, w));
            const bool m = p.isMuted (v), so = p.isSoloed (v), lk = p.isLocked (v);
            nine (m ? "sand" : "off", i.x + 155, y, 41, h); text ("M", i.x + 175.5f, y + h / 2, 28, m ? cBg : cText, MID, 0); nine (so ? "lamp" : "off", i.x + 201, y, 41, h); text ("S", i.x + 221.5f, y + h / 2, 28, so ? cBg : cText, MID, 0);
            const float lx = i.x + 247, ly = y + h / 2; nine (lk ? "sand" : "off", lx, y, 41, h); const uint32_t lc = lk ? cBg : cText; ring (lx + 20.5f, ly - 4, 7, 3, lc, 1, -PI / 2, PI / 2); rbox (lx + 9.5f, ly - 4, 22, 17, 2, lc, 1, lk ? 0 : 3);
            const int len = p.getLength (v), pc = p.getPlayColumn (v); const bool aud = p.isAudible (v);
            for (int c = 0; c < len; ++c)
            {
                const float x = gx + (float) c * cw, ww = cw - 6; if (! hits (x - 2, y - 2, ww + 4, h + 4)) continue; const int st = p.getStep (v, c);
                nine (st == 2 ? "lamp" : st ? "hit" : c % 4 ? "off" : "beat", x, y, ww, h); const float gh = p.getGhost (v, c); if (gh > 0) ring (x + ww / 2, y + h / 2, 12, 3, cSand, .35f + .5f * gh);
                const int sd = std::min (9, p.getSand (v, c)); for (int k = 0; k < sd; ++k) disc (x + 10 + (float) (k % 5) * 9, y + h - 10 - (float) (k / 5) * 8, 2.7f, st == 2 ? 0x4a4a20 : cSand, .95f);
                if (pc == c) rbox (x + 1, y + 1, ww - 2, h - 2, 7, cAcc, 1, 4);
            }
            if (! aud) fillR (gx, y, cw * 16, h, cBg, .6f);
            if (len < 16) { fillR (gx + (float) len * cw - 4, y + 6, 3, h - 12, cAcc); text (std::to_string (len), gx + ((float) len + .5f) * cw, y + h / 2, 28, cAcc, MID, 0); }
        }
        break;
    }
    case T_cloud:
    {
        rbox (i.x, i.y, i.w, i.h, 4, cBg); const Clip k = K; K = { std::max (K.x0, (int) i.x + 2), std::max (K.y0, (int) i.y + 2), std::min (K.x1, (int) (i.x + i.w) - 2), std::min (K.y1, (int) (i.y + i.h) - 2) };
        const float b = i.h / 48; for (int j = 0; j < 48 && j < (int) profile.size(); ++j) fillR (i.x, i.y + i.h - (float) (j + 1) * b, i.w, b - 1, cAcc, .03f + .12f * profile[(size_t) j]);
        for (size_t d = 0; d < dots.size(); ++d) disc (dots[d].x, dots[d].y, dots[d].r, dots[d].c ? cHumus : cAcc, dots[d].a);
        K = k; rbox (i.x, i.y, i.w, i.h, 4, cLine, 1, 2); const float sp = juce::jlimit (.15f, 3.0f, val (s, p.selectedVoice * (numVoiceParams + 2) + pDecay) * 3); char t[16]; snprintf (t, sizeof t, "%.2f s", sp); text ("GRAINS", i.x + 14, i.y + 24, 26, cDim, LEFT, .12f); text (t, i.x + i.w - 14, i.y + i.h - 22, 26, cDim, RIGHT); break;
    }
    case T_warn: { const uint32_t c[] { cAcc, mixc (cAcc, cSand, .5f), cSand, mixc (cSand, cHumus, .5f), 0xb38556 }; const int L = warnLevel (s); for (int j = 0; j < 5; ++j) { const float w = i.w / 5, x = i.x + (float) j * w; rbox (x, i.y, w - 8, i.h, 4, j < L ? mixc (cPanel, c[j], .85f) : cLine); text (std::to_string (j + 1), x + (w - 8) / 2, i.y + i.h / 2, 34, j < L ? cBg : cDim, MID, 0); } break; }
    case T_net:
        for (int a = 0; a < 8; ++a) for (int b = 0; b < 8; ++b) { const float w = p.getMyzel (a, b); if (w <= 0) continue; const Q3 q = thread (i, a, b); float o[2], n[2]; bez (q, 0, o); const uint32_t c = a == node ? cAcc : cLichen; const float al = .25f + .6f * w; for (int k = 1; k <= 14; ++k) { bez (q, (float) k / 14, n); line (o[0], o[1], n[0], n[1], mixc (cPanel, c, al), 2 + 4 * w); o[0] = n[0]; o[1] = n[1]; } bez (q, .78f, n); disc (n[0], n[1], 6, cLichen, .9f); }
        for (auto& q : spores) { float n[2]; bez (thread (i, q.a, q.b), (float) std::min (1.0, (tNow - q.t) / 380), n); disc (n[0], n[1], 8, cSand); }
        for (int v = 0; v < 8; ++v) { float x, y; nodeAt (i, v, x, y); disc (x, y, 40, cPanel); if (flash[v] > .02f) disc (x, y, 40, cAcc, .5f * flash[v]); ring (x, y, 40, v == node ? 4 : 2, v == node ? cAcc : 0x4b5642); text (SN[v], x, y + 1, 27, cText, MID, .02f); }
        break;
    case T_ring: { const float x = i.x + i.w / 2, y = i.y + i.h / 2, q = std::min (i.w, i.h) / 2, am = val (s, iKomp); for (int j = 0; j < 64; ++j) { const float a = TAU * (float) j / 64, r0 = q * .46f, r1 = r0 + q * .09f + q * .4f * std::min (1.0f, p.engine.getCompostBin (j)); line (x + std::sin (a) * r0, y - std::cos (a) * r0, x + std::sin (a) * r1, y - std::cos (a) * r1, cHumus, 5, .3f + .65f * am); } text (std::to_string (juce::roundToInt (am * 100)) + "%", x, y, 34, cText, MID); break; }
    case T_wear: for (int v = 0; v < 8; ++v) { const float w = i.w / 8, h = i.h - 36, x = i.x + (float) v * w + w * .2f, k = p.engine.getWear (v); fillR (x, i.y, w * .6f, h, cLine); fillR (x, i.y + h * (1 - k), w * .6f, h * k, mixc (cAcc, cHumus, k)); text (std::string (1, VN[v][0]), x + w * .3f, i.y + h + 21, 27, cDim, MID, 0); } break;
    case T_groove: { const float q = i.w / 16, y = i.y + i.h * .65f; line (i.x, y, i.x + i.w, y, cLine, 2); for (int j = 0; j < 16; ++j) { const float x = i.x + q * ((float) j + .5f); line (x, y - 9, x, y + 9, cDim, 2, .6f); disc (x + p.getGrooveOffset (j) * q, y - 26 - (j % 4 ? 0 : 9), 7, cAcc); } break; }
    case T_trail: { const int n = p.getTrailSize(); const float y = i.y + i.h / 2, x0 = i.x + 30, x1 = i.x + i.w - 30; line (x0, y, x1, y, cLine, 3); for (int j = 0; j < n; ++j) disc (n > 1 ? x0 + (x1 - x0) * (float) j / (float) (n - 1) : x0, y + std::sin ((float) j * 9) * 9, 8, cSand, .8f); if (n) disc (n > 1 ? x0 + (x1 - x0) * p.getTrailPos() / (float) (n - 1) : x0, y, 17, cAcc); break; }
    case T_warp:
    {
        const bool on = p.isTraunfallOn(); const float x0 = warpX0 (i), x1 = i.x + i.w - 24, a = i.y + 30, b = i.y + i.h - 34; line (x0, a, x1, a, cLine, 2); line (x0, b, x1, b, cLine, 2);
        for (int k = 0; k < 17; ++k) { const float x = x0 + (x1 - x0) * (float) k / 16, w = x0 + (x1 - x0) * p.getWarpedPosition ((float) k); line (x, a - 9, x, a + 9, cDim, 2, k % 4 ? .5f : .95f); line (x, a + 9, w, b - 9, on ? cAcc : cDim, 2, on ? .4f : .2f); disc (w, b, 7, on ? cAcc : cDim, on ? 1 : .5f); }
        text ("STRAIGHT", x0 - 18, a, 26, cDim, RIGHT, .02f); text ("TRAUN FALLS", x0 - 18, b, 26, cDim, RIGHT, .02f); if (on && raFlash > .05f) text ("STUTTER", x1, b + 19, 26, cSand, RIGHT, .06f, raFlash); break;
    }
    case T_slider: { const float y = i.y + i.h / 2, x0 = i.x + 14, x1 = i.x + i.w - 14, x = x0 + (x1 - x0) * normOf (s, i.prm); line (x0, y, x1, y, cLine, 3); line (x0, y, x, y, cAcc, 5, .7f); disc (x, y, 15, cAcc); break; }
    }
}

// ---------------------------------------------------------------- what a part shows now, as a number: it is drawn again when that changes
static int q (float v, int n = 100) { return (int) std::lround (v * (float) n); }
static uint64_t sig (Inst& s, const Item& i)
{
    auto& p = s.proc; uint64_t h = 7;
    switch (i.t)
    {
    case T_text: return mixh (hs (h, label (s, i)), textCol (s, i));
    case T_tile: return mixh (hs (h, label (s, i)), isOn (s, i));
    case T_knob: { const int k = prmOf (s, i); return hs (mixh (h, (uint64_t) q (normOf (s, k), 1000)), fmtParam (s, k)); }
    case T_warn: return (uint64_t) warnLevel (s);
    case T_wear: for (int v = 0; v < 8; ++v) h = mixh (h, (uint64_t) q (p.engine.getWear (v), 150)); return h;
    case T_ring: h = mixh (h, (uint64_t) q (val (s, iKomp))); if ((int) (tNow / 100) != 0) for (int j = 0; j < 64; ++j) h = mixh (h, (uint64_t) q (p.engine.getCompostBin (j), 24)); return h;
    case T_groove: for (int j = 0; j < 16; ++j) h = mixh (h, (uint64_t) (q (p.getGrooveOffset (j)) + 1000)); return h;
    case T_trail: return mixh (mixh (h, (uint64_t) p.getTrailSize()), (uint64_t) q (p.getTrailPos(), 200));
    case T_warp: h = mixh (h, p.isTraunfallOn()); for (int k = 1; k < 16; k += 3) h = mixh (h, (uint64_t) q (p.getWarpedPosition ((float) k), 1000)); return mixh (h, (uint64_t) (p.isTraunfallOn() ? q (raFlash, 6) : 0));
    case T_slider: return (uint64_t) q (normOf (s, i.prm), 1000);
    default: return h;
    }
}
struct CellSig { uint64_t c[8][16], n[8], tog[8][3], head; }; static CellSig gs;
static uint64_t vs[8]; static uint64_t netSig, nodeSig[8];
static void changes (Inst& s, Item& i, bool all)
{
    auto& p = s.proc; const float m = 26;
    if (i.t == T_grid)
    {
        const float cw = (i.w - GN) / 16, rh = (i.h - GT) / 8, gx = i.x + GN; uint64_t h = (uint64_t) q (val (s, origIndex (s, "groove"))); for (int c = 0; c < 16; ++c) h = mixh (h, (uint64_t) (q (p.getGrooveOffset (c)) + 1000)); if (h != gs.head) { gs.head = h; dirt (gx, i.y, cw * 16, GT); }
        for (int v = 0; v < 8; ++v)
        {
            const float y = i.y + GT + (float) v * rh, H = rh - 6; const bool sel = v == p.selectedVoice; h = mixh (mixh (mixh (3, sel), (uint64_t) (sel ? 0 : q (flash[v], 6))), (uint64_t) q (p.engine.getWear (v), 40)); if (h != gs.n[v]) { const bool big = (h ^ gs.n[v]) != 0 && sel != (gs.tog[v][2] >> 8 & 1); gs.n[v] = h; if (big) dirt (i.x - m, y - m, 149 + 2 * m, H + 2 * m); else dirt (i.x, y, 149, H); }
            const uint64_t t[3] { p.isMuted (v), p.isSoloed (v), (uint64_t) p.isLocked (v) | (uint64_t) sel << 8 }; for (int j = 0; j < 3; ++j) if (t[j] != gs.tog[v][j]) { gs.tog[v][j] = t[j]; dirt (i.x + 155 + (float) j * 46, y, 41, H); }
            const int len = p.getLength (v), pc = p.getPlayColumn (v), aud = p.isAudible (v);
            for (int c = 0; c < 16; ++c)
            {
                const int st = c < len ? p.getStep (v, c) : -1; h = mixh (mixh (mixh (mixh (5, (uint64_t) (st + 1)), (uint64_t) (c < len ? std::min (9, p.getSand (v, c)) : 0)), (uint64_t) (c < len ? q (p.getGhost (v, c), 20) : 0)), (uint64_t) ((c < len && pc == c) | aud << 1 | (c == len) << 2 | (c == len - 1) << 3));
                if (h != gs.c[v][c]) { const float x = gx + (float) c * cw; const bool glow = (uint64_t) (st + 1) != (gs.c[v][c] & 0); (void) glow; static int8_t was[8][16]; const bool big = was[v][c] != (int8_t) st; was[v][c] = (int8_t) st; gs.c[v][c] = h; if (big) dirt (x - m, y - m, cw - 6 + 2 * m, H + 2 * m); else dirt (x - 1, y - 1, cw - 4, H + 2); }
            }
        }
        return;
    }
    if (i.t == T_voices) { for (int v = 0; v < 8; ++v) { const bool sel = v == p.selectedVoice; const uint64_t h = sel ? 99 : (uint64_t) q (flash[v], 6); if (h != vs[v]) { const float w = i.w / 8; const bool big = sel || vs[v] == 99; vs[v] = h; if (big) dirt (i.x + (float) v * w - m, i.y - m, w + 2 * m, i.h + 2 * m); else dirt (i.x + (float) v * w + 3, i.y, w - 6, i.h); } } return; }
    if (i.t == T_net)
    {
        uint64_t h = (uint64_t) (node + 2); for (int a = 0; a < 8; ++a) for (int b = 0; b < 8; ++b) h = mixh (h, (uint64_t) q (p.getMyzel (a, b))); if (h != netSig) { netSig = h; dirt (i.x, i.y, i.w, i.h); }
        for (int v = 0; v < 8; ++v) { const uint64_t f = (uint64_t) q (flash[v], 8); if (f != nodeSig[v]) { nodeSig[v] = f; float x, y; nodeAt (i, v, x, y); dirt (x - 43, y - 43, 86, 86); } }
        static std::vector<std::pair<float, float>> old; for (auto& o : old) dirt (o.first - 10, o.second - 10, 20, 20); old.clear(); for (auto& sp : spores) { float n[2]; bez (thread (i, sp.a, sp.b), (float) std::min (1.0, (tNow - sp.t) / 380), n); dirt (n[0] - 10, n[1] - 10, 20, 20); old.push_back ({ n[0], n[1] }); }
        return;
    }
    if (i.t == T_cloud) { if (cloudClear) { dirt (i.x, i.y, i.w, i.h); cloudClear = false; dotsDrawn = dots.size(); } for (; dotsDrawn < dots.size(); ++dotsDrawn) { const auto& d = dots[dotsDrawn]; dirt (d.x - d.r - 1, d.y - d.r - 1, 2 * d.r + 2, 2 * d.r + 2); } }
    const uint64_t h = i.t == T_cloud ? (uint64_t) q (val (s, p.selectedVoice * (numVoiceParams + 2) + pDecay)) : sig (s, i);
    if (h != i.sig || all) { i.sig = h; const float g = i.t == T_tile ? m : i.t == T_warn ? 14 : 2; dirt (i.x - g, i.y - g, i.w + 2 * g, i.h + 2 * g); }
}

// ================================================================ the browser
static const float RH = 68; static const int ROWS = 8;
struct Hot { float x, y, w, h; int id; std::string l; bool on; }; static std::vector<Hot> hot; static uint64_t brSig = 0;
enum { B_UP = 1, B_HEAR, B_LOAD, B_CLOSE, B_DEL, B_ROW = 100, B_PATH = 1000 };
static void layBrowser (Inst& s)
{
    auto& b = s.br; hot.clear(); const bool pr = b.mode == Browser::Preset; std::vector<std::string> path { pr ? "PRESETS" : "DRIVES" }; path.insert (path.end(), b.path.begin(), b.path.end());
    std::vector<float> w; for (auto& t : path) w.push_back (std::min (400.0f, textW (t, 28, .03f) + 34)); size_t st = 0; auto sum = [&] { float q = 0; for (size_t i = st; i < w.size(); ++i) q += w[i] + 6; return q; }; while (st + 1 < w.size() && sum() > 842) ++st;
    float x = 430; for (size_t i = st; i < path.size(); ++i) { hot.push_back ({ x + 1, 6, w[i] - 2, 56, B_PATH + (int) i, path[i], i + 1 == path.size() }); x += w[i] + 6; }
    const bool dir = b.sel < (int) b.list.size() && b.list[(size_t) b.sel].dir, user = pr && ! b.path.empty() && b.path[0] == "USER";
    hot.push_back ({ 1021, 72, 250, 100, B_UP, "UP", false }); hot.push_back ({ 1021, 182, 250, 100, B_HEAR, pr ? "SAVE" : "HEAR", s.clipOn }); hot.push_back ({ 1021, 292, 250, 100, B_LOAD, dir ? "OPEN" : "LOAD", true }); if (user && ! b.list.empty()) hot.push_back ({ 1021, 402, 250, 100, B_DEL, b.confirm ? "SURE?" : "DELETE", b.confirm != 0 }); hot.push_back ({ 1021, 522, 250, 100, B_CLOSE, "CLOSE", false });
}
static void drawBrowser (Inst& s)
{
    auto& b = s.br; std::lock_guard<std::mutex> l (b.mx); const char* t = b.mode == Browser::Sample ? "SAMPLE · " : b.mode == Browser::Imprint ? "IMPRINT" : "PRESET"; text (std::string (t) + (b.mode == Browser::Sample ? VN[b.voice] : ""), 16, 34, 34, cAcc, LEFT, .12f);
    for (auto& h : hot) underTile (h.x, h.y, h.w, h.h, h.on || h.id == brPress); flat (8, 72, 1000, 550, cPanel);
    for (auto& h : hot) { const bool on = h.on || h.id == brPress; nine (on ? "lamp" : "off", h.x, h.y, h.w, h.h); text (h.l, h.x + h.w / 2, h.y + h.h / 2 + 1, h.id >= B_PATH ? 28 : 34, on ? cBg : cText, MID, .03f, 1, h.w - 16); }
    const int n = (int) b.list.size(), top = (int) std::lround (b.top); if (! n) text (b.busy ? "reading ..." : "nothing here", 40, 110, 32, cDim, LEFT, .03f);
    for (int r = 0; r < ROWS && r + top < n; ++r)
    {
        const auto& e = b.list[(size_t) (r + top)]; const float y = 76 + (float) r * RH; const bool on = r + top == b.sel; if (on) nine ("soft", 16, y + 2, 972, RH - 8);
        if (e.dir) { const float P2[][2] { { 30, 18 }, { 44, 18 }, { 50, 24 }, { 68, 24 }, { 68, 46 }, { 30, 46 }, { 30, 18 } }; for (int k = 0; k < 6; ++k) line (P2[k][0], y + P2[k][1], P2[k + 1][0], y + P2[k + 1][1], cSand, 3); text (">", 966, y + 32, 30, cDim, MID, 0); } else disc (49, y + 32, 6, cAcc);
        text (e.name, 90, y + 33, 32, on ? 0xe6f59a : cText, LEFT, .03f, 1, 850);
    }
    if (n > ROWS) { fillR (998, 76, 5, 540, cLine); fillR (998, 76 + 540 * (float) top / (float) n, 5, std::max (24.0f, 540.0f * ROWS / (float) n), cAcc); }
}
static uint64_t sigBrowser (Inst& s) { std::lock_guard<std::mutex> l (s.br.mx); layBrowser (s); uint64_t h = (uint64_t) (s.br.mode * 31 + s.br.busy + 2); for (auto& t : hot) h = mixh (hs (mixh (h, (uint64_t) t.x), t.l), t.on || t.id == brPress); h = mixh (mixh (mixh (h, (uint64_t) s.br.sel), (uint64_t) std::lround (s.br.top)), s.br.list.size()); if (! s.br.list.empty()) h = hs (hs (h, s.br.list.front().name), s.br.list.back().name); return h; }

// ================================================================ one picture
static std::string msgShown; static bool wasBr = false;
static void drain (Inst& s, bool show)
{
    auto& e = s.proc.engine; auto& p = s.proc; const Item* cl = nullptr; if (curPage >= 0) for (auto& i : P[curPage]) if (i.t == T_cloud) cl = &i;
    { const auto sc = e.hitFifo.read (e.hitFifo.getNumReady()); auto f = [&] (int a, int n) { for (int i = a; i < a + n; ++i) { const auto& h = e.hitBuf[(size_t) i]; if (! show) continue; flash[h.voice] = 1; if (h.voice == p.selectedVoice) { dots.clear(); cloudClear = true; } } }; f (sc.startIndex1, sc.blockSize1); f (sc.startIndex2, sc.blockSize2); }
    { const float span = juce::jlimit (.15f, 3.0f, val (s, p.selectedVoice * (numVoiceParams + 2) + pDecay) * 3); const auto sc = e.grainFifo.read (e.grainFifo.getNumReady()); auto f = [&] (int a, int n) { for (int i = a; i < a + n; ++i) { const auto& d = e.grainBuf[(size_t) i]; if (! show || ! cl || d.voice != p.selectedVoice || dots.size() > 1500) continue; dots.push_back ({ cl->x + 6 + (cl->w - 12) * std::min (1.0f, d.t / span), cl->y + cl->h - 6 - (cl->h - 12) * juce::jlimit (0.0f, 1.0f, d.pos), 2.5f + std::min (5.0f, d.amp * 7), juce::jlimit (.15f, .9f, .25f + d.amp), d.compost }); } }; f (sc.startIndex1, sc.blockSize1); f (sc.startIndex2, sc.blockSize2); }
    { const auto sc = p.sporeFifo.read (p.sporeFifo.getNumReady()); auto f = [&] (int a, int n) { for (int i = a; i < a + n; ++i) if (show && spores.size() < 48) spores.push_back ({ p.sporeBuf[(size_t) i].from, p.sporeBuf[(size_t) i].to, tNow }); }; f (sc.startIndex1, sc.blockSize1); f (sc.startIndex2, sc.blockSize2); }
}
extern "C" const uint32_t* tw_ui_px (void) { return px.empty() ? nullptr : px.data(); }
extern "C" int tw_ui_frame (int id, int page, double now, int all, tw_rect* out, int max)
{
    std::lock_guard<std::mutex> rl (registryMx()); auto& R = registry(); if (R.empty()) return 0;
    Inst* s = nullptr; for (auto* i : R) if (i->id == id) s = i; if (! s) { for (auto* i : R) if (i == cur) s = i; if (! s) s = R.back(); }
    build (*s); for (auto* i : R) i->uiPage = i == s ? page : -1;
    if (page < 0) { if (cur) for (auto* i : R) i->fingers = 0; curPage = -1; return 0; }
    const double dt = std::min (200.0, now - tNow); tNow = now;
    const bool fresh = s != cur || page != curPage;
    if (fresh) { if (cur != s) { node = -1; cut = false; } cur = s; curPage = page; if (page != 4) { cut = false; node = -1; } dots.clear(); cloudClear = true; spores.clear(); pressed = nullptr; drain (*s, false); all = 1; avSeen = s->proc.getAvalancheCount(); raSeen = s->proc.getRatchetCount(); }
    if (fresh && s->br.mode != Browser::None && wasBr) s->closeBrowser();   // another page: the list closes
    drain (*s, true);
    const float k = std::pow (.82f, (float) dt / 33); for (auto& f : flash) { f *= k; if (f < .02f) f = 0; } raFlash *= std::pow (.85f, (float) dt / 33); avFlash *= std::pow (.9f, (float) dt / 33);
    if (s->proc.getAvalancheCount() != avSeen) { avSeen = s->proc.getAvalancheCount(); avFlash = std::min (1.0f, .3f + (float) s->proc.getLastAvalanche() / 20); } if (s->proc.getRatchetCount() != raSeen) { raSeen = s->proc.getRatchetCount(); raFlash = 1; }
    spores.erase (std::remove_if (spores.begin(), spores.end(), [] (auto& q) { return tNow - q.t > 380; }), spores.end());
    { auto src = s->proc.engine.getSource (s->proc.selectedVoice); if (src.get() != profSrc) { profSrc = src.get(); profKeep = src; profile.assign (48, 0); if (src) { const int n = src->data.getNumSamples(); const float* d = src->data.getReadPointer (0); for (int i = 0; i < n; ++i) { auto& q = profile[(size_t) ((int64_t) i * 48 / std::max (1, n))]; q = std::max (q, std::abs (d[i])); } } dots.clear(); cloudClear = true; } }
    static int selWas = -1; if (selWas != s->proc.selectedVoice) { selWas = s->proc.selectedVoice; dots.clear(); cloudClear = true; }
    // the wheel in an open list
    { const float a = s->wheelAcc; const int st = (int) a; if (st && s->br.mode != Browser::None) { s->wheelAcc = a - (float) st; s->wheelStep (st); } }
    const bool br = s->br.mode != Browser::None; if (br != wasBr) { wasBr = br; all = 1; }
    const std::string msg = s->getMsg(); if (msg != msgShown) { msgShown = msg; dirt (200, 262, 880, 104); }
    dirty.reserve (64);
    if (br) { const uint64_t h = sigBrowser (*s); if (h != brSig || all) { brSig = h; dirty.clear(); dirt (0, 0, PAGE_W, PAGE_H); } }
    else for (auto& i : P[page]) changes (*s, i, all != 0);
    if (all) { dirty.clear(); dirt (0, 0, PAGE_W, PAGE_H); }
    if (dirty.size() > (size_t) max || dirty.size() > 60) { dirty.clear(); dirt (0, 0, PAGE_W, PAGE_H); }
    int n = 0;
    for (auto& d : dirty)
    {
        K = { d.x, d.y, d.x + d.w, d.y + d.h };
        for (int y = K.y0; y < K.y1; ++y) memcpy (&px[(size_t) y * PAGE_W + (size_t) K.x0], &mossBg[(size_t) y * PAGE_W + (size_t) K.x0], (size_t) d.w * 4);
        if (br) drawBrowser (*s);
        else { for (auto& i : P[page]) if (i.t == T_panel && hits (i.x, i.y, i.w, i.h)) draw (*s, i); for (auto& i : P[page]) if (hits (i.x - TM, i.y - TM, i.w + 2 * TM, i.h + 2 * TM)) drawUnder (*s, i); for (auto& i : P[page]) if (i.t != T_panel && hits (i.x - 2, i.y - 2, i.w + 4, i.h + 4)) draw (*s, i); }
        if (! msgShown.empty()) { flat (220, 272, 840, 84, cPanel); text (msgShown, 640, 314, 32, cAcc, MID, .03f, 1, 800); }
        out[n++] = d;
    }
    dirty.clear(); K = { 0, 0, PAGE_W, PAGE_H }; return n;
}

// ================================================================ touch
struct Finger { bool down = false; const Item* i = nullptr; int v = -1, n = 0, hot = 0; float sx = 0, sy = 0, top = 0; bool moved = false; }; static Finger F[10];
static bool in (float x, float y, float a, float b, float w, float h) { return x >= a && y >= b && x < a + w && y < b + h; }
static void act (Inst& s, const Item& i)
{
    const auto& d = i.id; auto& p = s.proc;
    if (d == "preset_prev") s.stepPreset (-1); else if (d == "preset_next") s.stepPreset (1); else if (d == "preset") s.openBrowser (Browser::Preset); else if (d == "preset_save") s.post ([&s] { s.saveUser(); });
    else if (d == "play" || d == "play2") s.uiNorm (iPlay, val (s, iPlay) > .5f ? 0 : 1);
    else if (d == "tool_step") tool = STEP; else if (d == "tool_accent") tool = ACCENT; else if (d == "tool_length") tool = LENGTH; else if (d == "tool_clear") tool = CLEAR;
    else if (d == "sample") s.openBrowser (Browser::Sample); else if (d == "load") s.openBrowser (Browser::Imprint); else if (d == "builtin") { const int v = p.selectedVoice; s.post ([&s, v] { s.proc.resetVoiceSample (v); }); }
    else if (d == "avalanche_go") p.triggerLawine(); else if (d == "cut") { cut = ! cut; node = -1; } else if (d.compare (0, 4, "div_") == 0) s.uiNorm (iDiv, (float) (d[4] - '0') / 4);
    else if (d == "fresh") p.freshCompost(); else if (d == "roll") s.post ([&s] { s.proc.randomize(); s.changed[H_TRAIL].store (1); }); else if (d == "target_pattern") s.uiNorm (iTgt, 0); else if (d == "target_sound") s.uiNorm (iTgt, .5f); else if (d == "target_all") s.uiNorm (iTgt, 1);
    else if (d == "tf_on") s.uiNorm (iTf, p.isTraunfallOn() ? 0 : 1);
}
static void brTap (Inst& s, int h)
{
    if (h == B_UP) s.up(); else if (h == B_CLOSE) s.closeBrowser(); else if (h == B_LOAD) s.loadSelected(); else if (h >= B_PATH) s.jump (h - B_PATH);
    else if (h == B_HEAR && s.br.mode == Browser::Preset) s.post ([&s] { if (! s.saveUser().empty()) { { std::lock_guard<std::mutex> l (s.br.mx); s.br.path = { "USER" }; s.br.fulls = { "2" }; s.br.sel = 1 << 20; } s.rescan(); } });
    else if (h == B_DEL) { std::string f; { std::lock_guard<std::mutex> l (s.br.mx); if (! s.br.confirm) { s.br.confirm = 1; return; } s.br.confirm = 0; if (s.br.sel < (int) s.br.list.size()) f = s.br.list[(size_t) s.br.sel].full; } const std::string own = s.dir + "/user/presets/"; if (f.compare (0, own.size(), own) == 0) s.post ([&s, f] { remove (f.c_str()); s.rescan(); }); }
}
static void slide (Inst& s, const Item& i, float x) { if (i.t == T_slider) s.uiNorm (i.prm, (x - i.x - 14) / (i.w - 28)); else s.scrub ((x - i.x - 30) / (i.w - 60)); }
extern "C" void tw_ui_finger (int f, int ph, float x, float y)
{
    std::lock_guard<std::mutex> rl (registryMx()); Inst* s = nullptr; for (auto* i : registry()) if (i == cur) s = i; if (! s || f < 0 || f > 9) return; auto& g = F[f]; auto& p = s->proc;
    if (ph == 0)
    {
        g = {}; g.down = true; g.sx = x; g.sy = y; ++s->fingers; if (curPage < 0) return;
        if (s->br.mode != Browser::None)
        {
            for (auto& h : hot) if (in (x, y, h.x, h.y, h.w, h.h)) { g.hot = h.id; brPress = h.id; if (h.id == B_HEAR && s->br.mode != Browser::Preset) s->hear (true); return; }
            if (in (x, y, 8, 72, 1000, 550)) { g.hot = B_ROW; std::lock_guard<std::mutex> l (s->br.mx); g.top = s->br.top; g.v = (int) std::lround (s->br.top) + (int) ((y - 76) / RH); } return;
        }
        for (auto it = P[curPage].rbegin(); it != P[curPage].rend(); ++it)
        {
            const Item& i = *it; if (i.t == T_panel || i.t == T_text || i.t == T_knob || ! in (x, y, i.x, i.y, i.w, i.h)) continue; g.i = &i;
            if (i.t == T_tile) pressed = &i;                                                      // acts when the finger lifts on it
            else if (i.t == T_voices) { s->sel ((int) ((x - i.x) / (i.w / 8))); p.audition (p.selectedVoice); }
            else if (i.t == T_slider || i.t == T_trail) slide (*s, i, x);
            else if (i.t == T_net) { int v = -1; for (int k = 0; k < 8; ++k) { float a, b; nodeAt (i, k, a, b); if (std::hypot (a - x, b - y) < 48) v = k; } if (v < 0) node = -1; else if (cut) for (int j = 0; j < 8; ++j) p.setMyzel (v, j, 0); else if (node < 0) node = v; else if (node == v) node = -1; else { const float w = p.getMyzel (node, v); p.setMyzel (node, v, w <= 0 ? .3f : w < .5f ? .6f : w < .8f ? .9f : 0); } }
            else if (i.t == T_grid)
            {
                const float cw = (i.w - GN) / 16, rh = (i.h - GT) / 8; const int v = (int) std::floor ((y - i.y - GT) / rh), c = (int) std::floor ((x - i.x - GN) / cw); if (v < 0 || v > 7) return;
                if (tool == CLEAR) { for (int k = 0; k < 16; ++k) p.setStep (v, k, 0); return; }
                if (c < 0) { const float q2 = x - i.x; if (q2 < 152) { s->sel (v); p.audition (v); } else if (q2 < 199) p.toggleMute (v); else if (q2 < 245) p.toggleSolo (v); else p.setLocked (v, ! p.isLocked (v)); return; }
                if (tool == LENGTH) { p.setLength (v, c + 1); return; } if (c >= p.getLength (v)) return;
                g.v = v; g.n = tool == ACCENT ? (p.getStep (v, c) == 2 ? 0 : 2) : (p.getStep (v, c) + 1) % 3; p.setStep (v, c, g.n);
            }
            return;
        }
        return;
    }
    if (! g.down) return;
    if (ph == 1)
    {
        if (std::hypot (x - g.sx, y - g.sy) > 14) g.moved = true;
        if (g.hot == B_ROW) { if (g.moved) { std::lock_guard<std::mutex> l (s->br.mx); s->br.top = juce::jlimit (0.0f, (float) std::max (0, (int) s->br.list.size() - ROWS), g.top - (y - g.sy) / RH); } return; }
        if (! g.i) return; if (g.i->t == T_slider || g.i->t == T_trail) slide (*s, *g.i, x);
        else if (g.i->t == T_grid && g.v >= 0) { const int c = (int) std::floor ((x - g.i->x - GN) / ((g.i->w - GN) / 16)); if (c >= 0 && c < p.getLength (g.v)) p.setStep (g.v, c, g.n); }
        else if (g.i->t == T_tile) pressed = in (x, y, g.i->x - 12, g.i->y - 12, g.i->w + 24, g.i->h + 24) ? g.i : nullptr;
        return;
    }
    g.down = false; s->fingers = std::max (0, s->fingers - 1);
    if (g.hot)
    {
        brPress = -1; if (g.hot == B_HEAR && s->br.mode != Browser::Preset) { s->hear (false); return; }
        if (g.hot == B_ROW) { if (g.moved) return; bool dir = false; { std::lock_guard<std::mutex> l (s->br.mx); if (g.v < 0 || g.v >= (int) s->br.list.size()) return; s->br.sel = g.v; s->br.confirm = 0; dir = s->br.list[(size_t) g.v].dir; } if (dir) s->enter (g.v); return; }
        for (auto& h : hot) if (h.id == g.hot && in (x, y, h.x - 12, h.y - 12, h.w + 24, h.h + 24)) { brTap (*s, g.hot); return; } return;
    }
    if (g.i && g.i->t == T_tile) { const bool ok = pressed == g.i; pressed = nullptr; if (ok) act (*s, *g.i); }
}
