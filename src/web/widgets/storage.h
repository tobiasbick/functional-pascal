// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_STORAGE_H
#define FPAS_WEB_STORAGE_H

// A session sees only the most recent explicit browser selection or drop.
// Keep a copy of the names and metadata. File handles stay in the host.
enum { WEB_FILES = 1024, WEB_NAMES = 65535 };
typedef struct { uint64_t size; int64_t modified; } web_metadata;
static struct {
    char names[WEB_NAMES];
    web_metadata metadata[WEB_FILES];
    size_t count;
    uint32_t version;
} web_files;

// Validate components before copying a batch. A path is relative to the selected
// folder. No component can escape the virtual root or alias its parent.
static bool web_file_component(const char *p, size_t length) {
    return length && !(p[0] == '.' && (length == 1 || (length == 2 && p[1] == '.')));
}

// Replace the listing with count NUL-terminated UTF-8 paths in length bytes
// and their metadata. Reject a malformed batch without changing the session.
bool web_file_batch(const char *names, size_t length, const web_metadata *metadata, size_t count) {
    if (!names || !metadata || !count || count > WEB_FILES || length > WEB_NAMES) return false;
    size_t pos = 0;
    for (size_t i = 0; i < count; ++i) {
        size_t start = pos, part = pos;
        while (pos < length && names[pos]) {
            if (names[pos] == '\\') return false;
            if (names[pos] == '/') {
                if (!web_file_component(names + part, pos - part)) return false;
                part = pos + 1;
            }
            ++pos;
        }
        // Leave room for the "./" prefix and the terminator in CUI's path buffer.
        if (pos == length || pos - start > CUI__FB_PATH - 3 ||
            !web_file_component(names + part, pos - part)) return false;
        ++pos;
    }
    if (pos != length) return false;
    memcpy(web_files.names, names, length);
    memcpy(web_files.metadata, metadata, count * sizeof(*metadata));
    web_files.count = count;
    ++web_files.version;
    return true;
}

static bool web_folder_listed(const cui_file_entry *out, int n, const char *name, size_t length) {
    for (int i = 0; i < n; ++i)
        if (out[i].dir && !strncmp(out[i].name, name, length) && !out[i].name[length]) return true;
    return false;
}

_Static_assert(sizeof(cui_file_entry) == 24 && offsetof(cui_file_entry, size) == 8,
               "file selection entry ABI");

// Derive direct children from the selected files. Callers own out and names.
// Never use the path to call an operating system or browser file service.
int cui_web_file_list(void *user, const char *path, cui_file_entry *out, int cap,
                         char *names, size_t names_cap, bool hidden) {
    (void)user;
    if (!path || !out || !names) return -1;
    if (path[0] == '.' && (!path[1] || path[1] == '/')) ++path;
    if (*path == '/') ++path;
    size_t prefix = strlen(path);
    bool found = prefix == 0;
    int n = 0;
    const char *entry = web_files.names;
    for (size_t i = 0; i < web_files.count; ++i) {
        const char *p = entry;
        entry += strlen(entry) + 1;
        if (prefix) {
            if (strncmp(p, path, prefix) || p[prefix] != '/') continue;
            p += prefix + 1;
            found = true;
        }
        if (!hidden && *p == '.') continue;
        const char *slash = strchr(p, '/');
        size_t length = slash ? (size_t)(slash - p) : strlen(p);
        if (slash && web_folder_listed(out, n, p, length)) continue;
        if (n >= cap || length >= names_cap) return -1;
        memcpy(names, p, length);
        names[length] = 0;
        out[n++] = (cui_file_entry){names, slash != NULL, slash ? 0 : web_files.metadata[i].size,
                                   slash ? 0 : web_files.metadata[i].modified};
        names += length + 1;
        names_cap -= length + 1;
    }
    return found ? n : -1;
}

static cui_id web_list_id;

// Return the keyboard list ID and public state of the most recently
// submitted browser. This also covers a browser inside a file dialog.
cui_id web_file_list_id(void) { return web_list_id ^ 0x115Du; }

static cui__fb_state *web_listing(cui_ctx *ui) {
    return cui_state(ui, web_list_id, sizeof(cui__fb_state));
}

static const cui_file_entry *web_file_row(cui_ctx *ui, cui_id row) {
    cui__fb_state *s = web_listing(ui);
    if (!s || !s->ent) return NULL;
    for (int i = 0; i < s->n; ++i)
        if (row == cui__hash(&i, sizeof i, web_list_id ^ 0x20E5u)) return &s->ent[i];
    return NULL;
}

// Return the visible row name without a formatted date or size.
const char *web_file_name(cui_ctx *ui, cui_id row) {
    const cui_file_entry *entry = web_file_row(ui, row);
    return entry ? entry->name : NULL;
}

// Return true for a folder row in the submitted file browser.
bool web_file_directory(cui_ctx *ui, cui_id row) {
    const cui_file_entry *entry = web_file_row(ui, row);
    return entry && entry->dir;
}

// Return the selected row ID or zero for no selection.
cui_id web_file_selection(cui_ctx *ui) {
    cui__fb_state *s = web_listing(ui);
    return s && s->sel >= 0 && s->sel < s->n ?
        cui__hash(&s->sel, sizeof s->sel, web_list_id ^ 0x20E5u) : 0;
}

// Return the one-based sort column. Negative values mean descending order.
int web_file_sort(cui_ctx *ui) {
    cui__fb_state *s = web_listing(ui);
    return s ? (s->sort + 1) * (s->desc ? -1 : 1) : 0;
}

// Use the same CUI filtering, sorting and keyboard handling inside the picker
// and standalone browser. Reload when a new batch replaces the old selection.
cui_file_browser_result cui_file_browser_ex(cui_ctx *ui, const char *key, char *path,
                                           size_t cap, const cui_file_browser_opts *opts) {
    cui_file_browser_opts style = opts ? *opts : (cui_file_browser_opts){0};
    if (!style.list) {
        cui_id id = cui_make_id(ui, key ? key : "files");
        web_list_id = id;
        uint32_t *seen = cui_state(ui, id ^ 0xFBBA7C01u, sizeof(*seen));
        cui__fb_state *s = cui_state(ui, id, sizeof(*s));
        if (!seen || !s) return (cui_file_browser_result){.error = true};
        uint32_t version = (web_files.version << 1) | (uint32_t)style.hidden;
        if (*seen != version) {
            if (s->init && (*seen >> 1) != (version >> 1)) {
                // A new selection revokes the previous tree and its navigation history.
                s->hn = s->hpos = s->typed_n = 0;
                if (path && cap >= 2) { path[0] = '.'; path[1] = 0; }
            }
            *seen = version;
            web_target = 0; // Discard pending activation of a row in the previous batch.
            s->reload = true;
        }
        style.list = cui_web_file_list;
        style.no_places = true;
        style.max_entries = (WEB_NAMES + 39) / 40; // CUI reserves 40 name bytes per entry.
    }
    return web_browser(ui, key, path, cap, &style);
}

// Return plain text for one public terminal line. CUI removes its own
// escape sequences. Never copy the input buffer or command history.
const char *web_terminal_line(cui_ctx *ui, const cui_terminal_buffer *t, int index) {
    if (!t || !t->line_cap || index < 0 || index >= t->count) return NULL;
    const cui_terminal_line *line = cui__tm_line(t, index);
    size_t cap = line->len < 4095 ? line->len + 1 : 4096;
    char *text = cui__frame_alloc(ui, cap);
    if (!text) return NULL;
    size_t length = cui__tm_copy_line(t, index, 0, UINT32_MAX, text, cap);
    text[length] = 0;
    return text;
}

#endif
