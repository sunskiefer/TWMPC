/* TWMPC: TRAUNWERK (Christoph Campregher, trockenmoos) on MPC OS. MPC OS port by L'Cronx. AGPL-3.0.
 * The seam between the screen thread (screen.c, C) and the plugin (engine.cpp, ui.cpp). */
#pragma once
#include <stdint.h>
#define PAGE_W 1280
#define PAGE_H 628
#define NPAGES 10
#define NIDS 8              /* instances that can be told apart on the display (the id picture in the page's corner) */
#ifdef __cplusplus
extern "C" {
#endif
void tw_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
/* the screen thread draws the instance whose page MPC shows. id: read off the page (-1: not readable) */
typedef struct { int x, y, w, h; } tw_rect;
/* draws what changed on that page into tw_ui_px(); returns the number of changed rectangles. page -1: nothing is shown */
int tw_ui_frame(int id, int page, double now_ms, int all, tw_rect *out, int max);
const uint32_t *tw_ui_px(void);
void tw_ui_finger(int finger, int phase, float x, float y);   /* phase 0 down, 1 move, 2 up; page pixels */
int tw_ui_stop(void);                                          /* the last instance is going: the thread ends */
void screen_start(void);
void screen_stop(void);
#ifdef __cplusplus
}
#endif
