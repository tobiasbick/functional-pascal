/* Two-entry LRU cache of compiled XKB keymaps matched by exact bytes (bounded
 * at 1 MiB per map), so repeated wl_keyboard.keymap broadcasts (e.g. virtual
 * keyboards or layout toggles) avoid recompiling identical maps. Include
 * xkbcommon.h first; tests/test_wayland_keymap.c brings stand-ins for it. */
#ifndef CUI_WAYLAND_KEYMAP_H
#define CUI_WAYLAND_KEYMAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CUI__WL_KEYMAP_CACHE_MAX (1u << 20)

typedef struct cui__wl_keymap_entry {
    struct xkb_keymap *keymap;
    char *text;
    size_t len;
} cui__wl_keymap_entry;

typedef struct cui__wl_keymap_cache {
    cui__wl_keymap_entry slots[2];
    int next;
} cui__wl_keymap_cache;

static void cui__wl_keymap_cache_free(cui__wl_keymap_cache *c) {
    for (int i = 0; i < 2; i++) {
        if (c->slots[i].keymap) xkb_keymap_unref(c->slots[i].keymap);
        free(c->slots[i].text);
        c->slots[i].keymap = NULL;
        c->slots[i].text = NULL;
        c->slots[i].len = 0;
    }
    c->next = 0;
}

static bool cui__wl_keymap_apply(cui__wl_keymap_cache *c, struct xkb_context *xkb,
        struct xkb_keymap **keymap_io, struct xkb_state **state_io, uint32_t *repeat_key_io,
        const char *text, size_t len) {
    if (!c || !xkb || !keymap_io || !state_io || !text || len == 0) return false;
    struct xkb_keymap *keymap = NULL;
    int hit = -1;
    if (len <= CUI__WL_KEYMAP_CACHE_MAX) {
        for (int i = 0; i < 2; i++) {
            if (c->slots[i].keymap && c->slots[i].text && c->slots[i].len == len &&
                memcmp(c->slots[i].text, text, len) == 0) {
                keymap = xkb_keymap_ref(c->slots[i].keymap);
                hit = i;
                break;
            }
        }
    }
    if (!keymap)
        keymap = xkb_keymap_new_from_buffer(xkb, text, len, XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
    if (!keymap) return false;
    if (keymap == *keymap_io && *state_io) {
        /* The modifiers and the layout in use stay as they are: the protocol promises
         * wl_keyboard.modifiers after enter, not after keymap, so a fresh state here
         * could drop a Shift that is still held. */
        if (hit >= 0) c->next = hit ^ 1;
        xkb_keymap_unref(keymap);
        return false;
    }
    struct xkb_state *state = xkb_state_new(keymap);
    if (!state) {
        xkb_keymap_unref(keymap);
        return false;
    }
    if (hit >= 0) {
        c->next = hit ^ 1;
    } else if (len <= CUI__WL_KEYMAP_CACHE_MAX) {
        char *copy = malloc(len);
        if (copy) {
            memcpy(copy, text, len);
            int slot = c->next & 1;
            c->next = slot ^ 1;
            if (c->slots[slot].keymap) xkb_keymap_unref(c->slots[slot].keymap);
            free(c->slots[slot].text);
            c->slots[slot].keymap = xkb_keymap_ref(keymap);
            c->slots[slot].text = copy;
            c->slots[slot].len = len;
        }
    }
    if (*state_io) xkb_state_unref(*state_io);
    if (*keymap_io) xkb_keymap_unref(*keymap_io);
    *keymap_io = keymap;
    *state_io = state;
    if (repeat_key_io && *repeat_key_io && !xkb_keymap_key_repeats(keymap, *repeat_key_io)) *repeat_key_io = 0;
    return true;
}

#endif
