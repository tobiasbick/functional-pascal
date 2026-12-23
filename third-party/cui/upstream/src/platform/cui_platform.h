/* Interface between the shared app loop and a windowing backend. */
#ifndef CUI_PLATFORM_H
#define CUI_PLATFORM_H

#include "../cui_internal.h"
#include "cui/cui_app.h"
#include "cui/cui_render.h"

struct cui_app {
    cui_ctx *ui;
    cui_app_desc desc;
    struct {
        cui_window_backdrop initial;   /* requested at creation; the backend may choose an alpha-capable surface */
        bool opt_in;                   /* created with the explicit backdrop API, even for NONE */
        bool software_presenter;       /* the chosen native window presents software frames */
        cui_window_backdrop active;
        cui_window_backdrop pending;    /* NONE unless a backend deferred activation */
        uint8_t opacity;                /* used only by TRANSLUCENT */
        /* Optional: switch the native window and return the role actually applied (NONE on
         * opaque fallback). The shared loop sets the clear alpha and schedules presentation. */
        cui_window_backdrop (*apply)(cui_app *app, cui_window_backdrop role);
    } backdrop;
    char title[256];
    cui_gl_renderer *gl;
    cui_sw_renderer *sw;
    struct cui_gpu_renderer *gpu;       /* the platform's GPU renderer (CUI_D3D12, CUI_VULKAN or CUI_METAL builds) */
    uint8_t *sw_pixels;
    int sw_w, sw_h;
    bool software;
    bool running;
    bool intercept_close;      /* cui_app_set_intercept_close: a close request sets close_requested */
    bool close_requested;
    bool in_frame;
    bool presented_once;
    bool force_present;       /* software: the window needs the whole picture again (exposed, resized) */
    bool discard_frame;       /* a native frame change invalidated this frame's viewport */
    double last_time;
    double last_present;
    double hz, hz_checked;     /* display refresh rate (60 when the backend cannot tell) and when it was asked */
    double pace_start;         /* vsync check: start of the current run of animation frames */
    int pace_frames, pace_fast;
    bool vsync_off;            /* vsync was asked for, but the swap does not wait: pace by the clock */
    bool present_fast;         /* the backend presents without vsync for a window transition: pace by the clock */
    void (*frame_cb)(cui_ctx *ui, void *user);
    void *frame_user;
    bool in_live_resize;
    long wake_posted;          /* cui_app_wake told the backend since this frame began */
    void *plat;                /* backend state */
    bool title_bar;            /* the app draws the caption instead of the system */
    bool (*set_custom_title_bar)(cui_app *app, bool custom);   /* optional window-thread frame change */
    void *(*sw_surface)(cui_app *app, int width, int height, int *stride);   /* optional zero-copy software surface */
    char *clipboard;           /* last clipboard string handed to CUI */
    const char *screenshot_path;  /* CUI_SCREENSHOT: save a PNG and quit */
    int screenshot_frames;
    int frames;
    cui_window_placement placement;   /* the copy desc.placement points to, when one was given */
};

/* A burst of results must not fill the window's event queue. Only the first
 * caller posts. Clear the flag before the loop reads the results so that a
 * later publication gets its own frame. The reset is an exchange, as on MSVC,
 * and not a store: it reads what the last caller wrote, so the frame sees what
 * every caller published before its call, even through relaxed atomics. */
#ifdef _MSC_VER
#include <intrin.h>
static inline bool cui__app_wake_claim(cui_app *app) { return _InterlockedExchange(&app->wake_posted, 1) == 0; }
static inline void cui__app_wake_reset(cui_app *app) { _InterlockedExchange(&app->wake_posted, 0); }
#else
static inline bool cui__app_wake_claim(cui_app *app) { return __atomic_exchange_n(&app->wake_posted, 1, __ATOMIC_SEQ_CST) == 0; }
static inline void cui__app_wake_reset(cui_app *app) { (void)__atomic_exchange_n(&app->wake_posted, 0, __ATOMIC_SEQ_CST); }
#endif

/* Implemented by each backend. */
bool cui__plat_init(cui_app *app);
void cui__plat_shutdown(cui_app *app);
bool cui__plat_gl_create(cui_app *app, bool vsync);
void *cui__plat_gl_proc(const char *name);
void cui__plat_gl_swap(cui_app *app);
double cui__plat_refresh_hz(cui_app *app);   /* refresh rate of the window's display, 0 when unknown */
void cui__plat_gl_release(cui_app *app);   /* drop the GL context: the window goes on with software pictures */
void cui__plat_present(cui_app *app, const void *bgra, int w, int h, int stride);
/* software: shows only the part (x, y, pw, ph) of the buffer that changed; false when the
 * backend cannot, and the whole buffer is shown instead */
bool cui__plat_present_part(cui_app *app, const void *bgra, int w, int h, int stride, int x, int y, int pw, int ph);
void cui__plat_wait(cui_app *app, double timeout);   /* < 0 waits for the next event */
void cui__plat_wake(cui_app *app);                   /* ends cui__plat_wait; called from any thread */
void cui__plat_metrics(cui_app *app, float *w, float *h, float *scale, int *fb_w, int *fb_h);
void cui__plat_set_title(cui_app *app, const char *title);
void cui__plat_set_size(cui_app *app, int w, int h);
void cui__plat_show(cui_app *app);
void *cui__plat_native(cui_app *app);
void *cui__plat_native_display(cui_app *app);   /* Display * or wl_display *; NULL where the window needs none */
const char *cui__plat_name(void);
double cui__plat_now(void);
int cui__plat_system_dark(void);                      /* -1 unknown, 0 light, 1 dark */
bool cui__plat_file_dialog(cui_app *app, const cui_file_dialog_opts *o, char *out, size_t cap);
bool cui__plat_open_url(const char *url);

/* Shared helpers for backends. */
void cui__app_set_applied_backdrop(cui_app *app, cui_window_backdrop role);
void cui__app_render(cui_app *app);                   /* end frame (if open), render, present */
void cui__app_live_frame(cui_app *app);               /* run one frame from inside a resize loop */
void cui__app_request_close(cui_app *app);            /* the user asked to close the window */
void cui__app_set_clipboard_cache(cui_app *app, const char *utf8);
/* cui_platform_iface hooks of cui_title_bar, for backends that can drop the system's title bar */
bool cui__app_window_frame(void *user, cui_window_frame *frame);
void cui__app_window_button(void *user, cui_window_button button);

void cui__plat_maximize(cui_app *app);
void cui__plat_minimize(cui_app *app);
void cui__plat_restore(cui_app *app);
cui_window_state cui__plat_window_state(cui_app *app);   /* leaves fullscreen to cui__plat_is_fullscreen */
/* Enters or leaves fullscreen. cui_app.c calls it only for a change, and enters only from a window
 * that is not minimized. Leaving goes back to the size, place and maximized state before. */
void cui__plat_set_fullscreen(cui_app *app, bool on);
bool cui__plat_is_fullscreen(cui_app *app);              /* also while a fullscreen window is minimized */
void cui__plat_set_position(cui_app *app, int x, int y);
/* Fills in the normal size and place, and the state: maximized also for a minimized or a
 * fullscreen window that goes back to maximized. desc.placement, when set, has already set
 * desc.width and desc.height; cui__plat_init places the window and cui__plat_show opens it
 * maximized, and fullscreen for desc.fullscreen. */
void cui__plat_placement(cui_app *app, cui_window_placement *out);

#endif
