/* screen.c against pictures of MPC's display built from the real skin (tests/display.py): the page, its number and the track's number are found
 * on a display turned any way, MPC's own panel stays on top, and what is copied lands where it belongs */
#include "../src/screen.c"
void tw_log(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); puts(""); }
static uint32_t land[PAGE_W * PAGE_H];
int tw_ui_frame(int a, int b, double c, int d, tw_rect *e, int f) { (void)a;(void)b;(void)c;(void)d;(void)e;(void)f; return 0; }
const uint32_t *tw_ui_px(void) { return land; }
void tw_ui_finger(int a, int b, float c, float d) { printf("finger %d %d %.0f %.0f\n", a, b, c, d); }
int main(int n, char **v) {
    int bad = 0;
    for (int k = 1; k < n; k++) {
        int w, h, page, id, clip, rot, ox, oy; char path[300]; if (sscanf(v[k], "%[^:]:%d:%d:%d:%d:%d:%d:%d:%d", path, &w, &h, &page, &id, &clip, &rot, &ox, &oy) != 9) return 2;
        uint8_t *px = malloc((size_t)w * h * 4); FILE *f = fopen(path, "rb"); if (fread(px, 4, (size_t)w * h, f) != (size_t)w * h) return 3; fclose(f);
        fbmap_t m = {.map = px, .pitch = (uint32_t)w * 4, .w = (uint32_t)w, .h = (uint32_t)h, .fmt = DRM_FORMAT_XRGB8888}; overlay_t o; memset(&o, 0, sizeof o); o.fb_w = w; o.fb_h = h;
        int p = find_page(&m, &o); if (p < 0 && clip > 0) { o.rot = 3; o.lw = 1280; o.lh = 800; o.box_x = ox; o.box_y = oy; o.pl_x = 86; o.pl_y = 0; o.pw = PAGE_H; o.ph = PAGE_W; o.have_page = 1; p = page_known(&m, &o); }
        int i = p < 0 ? -9 : read_id(&m, &o), c = p < 0 ? -9 : read_clip(&m, &o); int good = p == page && i == id && abs(c - clip) <= 4 && (p < 0 || (o.rot == rot && o.box_x == ox && o.box_y == oy)); long wrong = 0;
        if (p >= 0 && c > 0) {   /* copy a numbered picture and read it back through the turn */
            for (int q = 0; q < PAGE_W * PAGE_H; q++) land[q] = (uint32_t)q; o.clip = c; o.buf[0].pitch = (uint32_t)o.pw * 4; o.buf[0].map = calloc((size_t)o.pw * o.ph, 4);
            put_rect(&o, land, 0, 0, PAGE_W, PAGE_H); put_rect(&o, land, 333, 77, 501, 45);
            for (int y = 0; y < PAGE_H; y++) for (int x = 0; x < PAGE_W; x++) { int a, b; ui_to_fb(o.rot, o.lw, o.lh, o.box_x + x, o.box_y + y, &a, &b); uint32_t g = ((uint32_t *)o.buf[0].map)[(b - o.pl_y) * o.pw + a - o.pl_x]; wrong += g != (x < c ? ((uint32_t)(y * PAGE_W + x) | 0xFF000000u) : 0); }
            touch_t t; memset(&t, 0, sizeof t); t.maxx = t.maxy = 2048; int a, b; ui_to_fb(o.rot, o.lw, o.lh, o.box_x + 400, o.box_y + 300, &a, &b); t.s[0].down = 1; t.s[0].x = a * 2048 / w; t.s[0].y = b * 2048 / h; if (k == 1) touch_sync(&o, &t, 1);
            free(o.buf[0].map);
        }
        good = good && !wrong; bad += !good; printf("%s  turned %d: page %d (%d), track %d (%d), covered from %d (%d), wrong pixels %ld\n", good ? "PASS" : "FAIL", rot, p, page, i, id, c, clip, wrong); free(px);
    }
    printf("%s\n", bad ? "FAILED" : "ALL PASS"); return bad;
}
