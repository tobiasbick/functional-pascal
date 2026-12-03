// [Documentation](../../SKILL.md)
/* Headless CUI reproduction. Replace build() and main() with the defect's steps.
 * The program returns 1 when it observes the defect and 0 otherwise. */
#include <cui/cui.h>
#include <cui/cui_render.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { WIDTH = 800, HEIGHT = 600 };

/** Builds one frame of the user interface under test. */
static void build(cui_ctx *ui) {
    cui_button(ui, "Target");
}

/** Runs the given number of frames at 60 frames per second. */
static void run(cui_ctx *ui, int frames) {
    for (int i = 0; i < frames; i++) {
        cui_begin_frame(ui, 1.0f / 60.0f);
        build(ui);
        cui_end_frame(ui);
    }
}

/** Paints the last frame with the software renderer and returns an FNV-1a hash of its pixels. */
static uint64_t frame_hash(cui_ctx *ui, cui_sw_renderer *sw) {
    unsigned char *pixels = malloc((size_t)WIDTH * HEIGHT * 4);
    if (!pixels) return 0;
    cui_sw_render(sw, cui_get_draw_data(ui), pixels, WIDTH, HEIGHT, WIDTH * 4, CUI_SW_RGBA);
    uint64_t hash = 1469598103934665603ull;
    for (size_t i = 0; i < (size_t)WIDTH * HEIGHT * 4; i++) hash = (hash ^ pixels[i]) * 1099511628211ull;
    free(pixels);
    return hash;
}

int main(void) {
    cui_sw_renderer *sw = cui_sw_create();
    cui_ctx *ui = cui_create(&(cui_ctx_desc){ .renderer = cui_sw_iface(sw) });
    cui_set_viewport(ui, WIDTH, HEIGHT, 1);
    cui_set_reduced_motion(ui, true);   /* animations snap, so results are deterministic */

    run(ui, 2);
    printf("frame %016llx, %d vertices\n", (unsigned long long)frame_hash(ui, sw), cui_get_draw_data(ui)->vertex_count);
    int defect = 0;   /* set to 1 when the observed result differs from the expected result */
    printf(defect ? "DEFECT: <observed result>\n" : "OK: <expected result>\n");

    cui_destroy(ui);
    cui_sw_destroy(sw);
    return defect;
}
