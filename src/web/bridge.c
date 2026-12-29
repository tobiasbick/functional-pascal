// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "cui.h"

#define API(name) __attribute__((export_name(#name)))
#define IMPORT(name) __attribute__((import_module("browser"),import_name(#name)))
#define CAP 65536u

_Static_assert(sizeof(cui_texture) == 4 && sizeof(cui_renderer_iface) == 16, "renderer ABI");
_Static_assert(sizeof(cui_ctx_desc) == 52 && offsetof(cui_ctx_desc, direction) == 44, "context ABI");
_Static_assert(sizeof(cui_vertex) == 64 && offsetof(cui_vertex, color) == 56, "vertex ABI");
_Static_assert(offsetof(cui_draw_data, clear_color) == 32 && offsetof(cui_draw_data, font_atlas) == 36, "atlas ABI");
_Static_assert(sizeof(cui_draw_data) == 48 && offsetof(cui_draw_data, commands) == 16, "draw ABI");
_Static_assert(sizeof(cui_draw_cmd) == 28 && offsetof(cui_draw_cmd, texture) == 16, "command ABI");
_Static_assert(sizeof(cui_button_opts) == 44 && offsetof(cui_button_opts, width) == 32, "button ABI");
_Static_assert(sizeof(cui_input_opts) == 64 && offsetof(cui_input_opts, width) == 36, "input ABI");

IMPORT(texture_create) void texture_create(cui_texture id, int w, int h, int format, const void *pixels);
IMPORT(texture_update) void texture_update(cui_texture id, int x, int y, int w, int h, const void *pixels, int stride);
IMPORT(texture_destroy) void texture_destroy(cui_texture id);
IMPORT(cursor) void cursor(int shape);
IMPORT(caret) void caret(float x, float y, float height);
IMPORT(copy) void copy(const char *text, size_t count);
IMPORT(emoji) int emoji(const char *text, int count, int size, unsigned char *pixels);

typedef struct { int32_t x, y; } point;
typedef point (*transform)(point);

typedef struct {
    cui_ctx *ui;
    cui_sw_renderer *renderer;
    char *clipboard;
    char text[CAP];
    uint8_t *pixels;
    int width, height, event, a, b, mods, count;
    float scale, seconds;
    bool drawing, ready, rendered, inset;
    cui_renderer_iface software;
} mailbox;

static mailbox *box;
static unsigned leases;
static void *reservation;
typedef struct segment {
    struct segment *previous;
    uintptr_t end;
} segment;
static segment *latest;
static uintptr_t arena_end;

// Return the core ABI revision. The loader checks it before allocation.
API(web_version) unsigned web_version(void) { return 0x01060005; }

// Reserve one zeroed page-aligned arena. Return zero on failure.
API(web_reserve) uintptr_t web_reserve(unsigned bytes) {
    if (reservation || !bytes || bytes > (1u << 26)) return 0;
    reservation = malloc(bytes + 65535u);
    if (!reservation) return 0;
    uintptr_t base = ((uintptr_t)reservation + 65535u) & ~(uintptr_t)65535;
    memset((void *)base, 0, bytes);
    arena_end = base + bytes;
    leases++;
    return base;
}

// Obtain an aligned region from the same size classes as the UI. Leave room
// for the allocator prefix, the final link and the shim's 16-byte header.
// Return the limit in the first word. The caller consumes it before use.
API(web_pages) uintptr_t web_pages(unsigned payload) {
    if (!reservation || !payload || payload % 8 || payload > (1u << 28) - 16) return 0;
    unsigned capacity = 3 * CAP;
    while (capacity - CAP < payload + 16) capacity = 2 * capacity + CAP;
    if (capacity > (1u << 28) - CAP) return 0;
    const unsigned size = capacity + CAP - 16;
    const uintptr_t floor = latest ? latest->end : arena_end;
    segment *skipped = NULL, *p;
    // Keep earlier free blocks out of the free list during this search.
    while ((p = malloc(size)) != NULL && (uintptr_t)p < floor) {
        p->previous = skipped;
        skipped = p;
    }
    while (skipped) {
        segment *next = skipped->previous;
        free(skipped);
        skipped = next;
    }
    if (!p) return 0;
    uintptr_t base = ((uintptr_t)(p + 1) + CAP - 1) & ~(uintptr_t)(CAP - 1);
    // Depending on the starting offset, the aligned range may lose one page.
    if (base + capacity > (uintptr_t)p + size) capacity -= CAP;
    if (capacity < payload + 16) { free(p); return 0; }
    p->previous = latest;
    p->end = base + capacity;
    memset((void *)base, 0, capacity);
    *(uintptr_t *)base = p->end - 8;
    latest = p;
    leases++;
    return base;
}

// Release the application arena after the last callback.
API(web_release) void web_release(void) {
    while (latest) {
        segment *previous = latest->previous;
        free(latest);
        latest = previous;
        leases--;
    }
    if (reservation) { free(reservation); reservation = NULL; leases--; }
}

// Return the number of outstanding arena, mailbox and clipboard leases.
API(web_live) unsigned web_live(void) { return leases; }

// Exercise the wasm32 indirect argument and result convention in both directions.
API(web_round) point web_round(point value, transform callback) {
    return callback(value);
}

static void set_clip(void *user, const char *text) {
    mailbox *m = user;
    if (!text) return;
    size_t n = strlen(text);
    if (n >= CAP) return;
    memcpy(m->clipboard, text, n + 1);
    copy(m->clipboard, n);
}
static const char *get_clip(void *user) { return ((mailbox *)user)->clipboard; }
static void set_cursor(void *user, cui_cursor shape) { (void)user; cursor(shape); }
static void set_rect(void *user, cui_rect rect) { (void)user; caret(rect.x, rect.y, rect.h); }
static bool draw_emoji(void *user, const char *text, int n, int size, unsigned char *data) {
    (void)user;
    return size > 0 && size <= 1024 && n > 0 && emoji(text, n, size, data);
}

// Mirror the software textures so that a lost context can present the same draw list.
static cui_texture create(void *user, int w, int h, cui_texture_format fmt, const void *pixels) {
    cui_renderer_iface *sw = user;
    cui_texture id = sw->texture_create(sw->user, w, h, fmt, pixels);
    if (id) texture_create(id, w, h, fmt, pixels);
    return id;
}

static void update(void *user, cui_texture id, int x, int y, int w, int h, const void *pixels, int stride) {
    cui_renderer_iface *sw = user;
    sw->texture_update(sw->user, id, x, y, w, h, pixels, stride);
    texture_update(id, x, y, w, h, pixels, stride);
}

static void destroy(void *user, cui_texture id) {
    cui_renderer_iface *sw = user;
    texture_destroy(id);
    sw->texture_destroy(sw->user, id);
}

// Tear down textures while the renderer and platform callbacks are valid.
API(web_close) void web_close(void) {
    if (!box) return;
    if (box->ui) cui_destroy(box->ui);
    if (box->renderer) cui_sw_destroy(box->renderer);
    free(box->pixels);
    if (box->clipboard) { free(box->clipboard); leases--; }
    free(box);
    box = NULL;
    leases--;
}

// Initialize one software context. Return zero after rolling back failed steps.
API(web_open) int web_open(void) {
    if (box || !reservation) return 0;
    box = calloc(1, sizeof(*box));
    if (!box) return 0;
    leases++;
    box->clipboard = calloc(CAP, 1);
    if (!box->clipboard) goto fail;
    leases++;
    box->renderer = cui_sw_create();
    if (!box->renderer) goto fail;
    box->software = cui_sw_iface(box->renderer);
    cui_ctx_desc desc = { .renderer = { &box->software, create, update, destroy } };
    box->ui = cui_create(&desc);
    if (!box->ui) goto fail;
    cui_platform_iface platform = { .user=box, .set_clipboard=set_clip, .get_clipboard=get_clip,
        .set_cursor=set_cursor, .set_text_input_rect=set_rect, .draw_emoji=draw_emoji };
    cui_set_platform(box->ui, &platform);
    cui_set_reduced_motion(box->ui, true);
    return 1;
fail:
    web_close();
    return 0;
}

// Resize in physical pixels. Preserve the old surface on invalid size or allocation failure.
API(web_surface) int web_surface(int width, int height, float scale, float seconds) {
    if (!box || width <= 0 || height <= 0 || width > 8192 || height > 8192 ||
        (unsigned)width * height > 16777216u || !(scale >= 0.25f && scale <= 8) ||
        !(seconds >= 0 && seconds <= 3600)) return 0;
    if (width != box->width || height != box->height) {
        size_t bytes = (size_t)width * height * 4;
        uint8_t *p = malloc(bytes);
        if (!p) return 0;
        free(box->pixels);
        box->pixels = p;
    }
    box->ready = false;
    box->width = width; box->height = height; box->scale = scale; box->seconds = seconds;
    cui_set_viewport(box->ui, width / scale, height / scale, scale);
    return 1;
}

// Borrow the completed draw list until the next surface change or frame.
API(web_draw) const cui_draw_data *web_draw(void) {
    return box && box->ready ? cui_get_draw_data(box->ui) : NULL;
}

// Rasterize only on demand. A fallback never runs the application a second time.
API(web_pixels) uint8_t *web_pixels(void) {
    const cui_draw_data *draw = web_draw();
    if (!draw) return NULL;
    if (!box->rendered) {
        cui_sw_render(box->renderer, draw, box->pixels, box->width, box->height,
                      4 * box->width, CUI_SW_RGBA);
        box->rendered = true;
    }
    return box->pixels;
}
// Borrow the event buffer. The browser writes at most CAP - 1 UTF-8 bytes.
API(web_text) char *web_text(void) { return box ? box->text : NULL; }
// Store a pending input event. FPAS decides when to deliver it to CUI.
API(web_stage) int web_stage(int event, int a, int b, int mods, unsigned count) {
    if (!box || count >= CAP || event < 1 || event > 10) return 0;
    box->event = event; box->a = a; box->b = b; box->mods = mods;
    box->count = (int)count;
    box->text[count] = 0;
    return 1;
}

static int deliver(mailbox *m) {
    switch (m->event) {
    case 1: cui_input_mouse_move(m->ui, m->a / 64.f, m->b / 64.f); break;
    case 2: if ((unsigned)m->a > 2) return -1;
        cui_input_mouse_button(m->ui, (cui_mouse_button)m->a, m->b != 0); break;
    case 3: cui_input_mouse_leave(m->ui); break;
    case 4: cui_input_scroll(m->ui, m->a / 64.f, m->b / 64.f); break;
    case 5: if ((unsigned)m->a >= CUI_KEY_COUNT) return -1;
        cui_input_key(m->ui, (cui_key)m->a, m->b != 0, m->mods); break;
    case 6: cui_input_text(m->ui, m->text); break;
    case 7: cui_input_focus(m->ui, m->a != 0); break;
    case 8: memcpy(m->clipboard, m->text, (size_t)m->count + 1);
        cui_input_key(m->ui, CUI_KEY_V, true, CUI_MOD_CTRL);
        cui_input_key(m->ui, CUI_KEY_V, false, CUI_MOD_CTRL);
        cui_input_key(m->ui, CUI_KEY_NONE, false, m->mods); break;
    case 9: case 10: break; // Composition preview and denied clipboard access.
    default: return -1;
    }
    return m->event;
}

// Borrow the current context for the shared FPAS view dispatcher.
API(web_context) cui_ctx *web_context(void) { return box ? box->ui : NULL; }

// Hold C strings until the end of the current frame.
API(web_string) char *web_string(const char *text, unsigned length) {
    if (!box || !box->drawing || length >= (1u << 28)) return NULL;
    char *s = cui_frame_alloc(box->ui, length + 1);
    if (!s) return NULL;
    if (length) memcpy(s, text, length);
    s[length] = 0;
    return s;
}

// Compute the same 32-bit text hash as the native dictionary.
API(web_hash) unsigned web_hash(const unsigned char *text, unsigned length) {
    unsigned code = 2166136261u;
    for (unsigned i = 0; i < length; ++i) code = (code ^ text[i]) * 16777619u;
    return code ^ (code >> 13);
}

// Execute one synchronous widget or platform operation. Borrow text only for this call.
API(web_ui) int web_ui(int op, int arg, const char *text, unsigned length) {
    if (!box || length >= CAP || (!text && length)) return -1;
    cui_ctx *ui = box->ui;
    switch (op) {
    case 1: return deliver(box);
    case 2: if (!box->pixels || box->drawing) return -1;
        if (arg < -2 || arg >= 2 * CUI_ACCENT_COUNT) return -1;
        box->ready = false;
        if (arg >= 0) {
            cui_set_theme(ui, (arg & 1) ? CUI_THEME_DARK : CUI_THEME_LIGHT);
            cui_set_accent(ui, (cui_accent)(arg >> 1));
        }
        cui_begin_frame(ui, box->seconds);
        // A full-window program owns its root layout and scroll containers.
        box->inset = arg != -2;
        if (box->inset)
            cui_box_begin(ui, &(cui_box){ .width=CUI_FILL, .height=CUI_FILL, .pad=24,
                .gap=12, .bg=CUI_COLOR_BACKGROUND, .scroll_y=true });
        box->drawing = true;
        return 0;
    case 3: if (!box->drawing) return -1;
        if (box->inset) cui_box_end(ui);
        cui_end_frame(ui);
        box->drawing = false;
        box->ready = true;
        box->rendered = false;
        return 0;
    case 4: return cui_needs_redraw(ui);
    case 5: { float t = cui_next_wakeup(ui); return t < 0 ? -1 : (int)ceilf(fminf(t,3600.f)*1000); }
    case 7: return box->a;
    case 8: return box->b;
    case 10: {
        char *s = web_string(text, length);
        if (!s) return -1;
        cui_text_ex(ui, s, NULL);
        return 0;
    }
    default: return -1;
    }
}
