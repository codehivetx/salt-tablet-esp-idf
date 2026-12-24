# Character Cell Grid Rendering Integration

## Overview

This document describes integrating LVGL character cell grid rendering with libghostty-vt for a true terminal emulator implementation on the ESP32-S3 Touch LCD 7 board. This replaces the current text widget overlay approach with proper character-cell-level rendering that supports ANSI styling, cursor positioning, and efficient dirty-region updates.

---

## Current State

The project currently uses `libghostty-vt` (Zig module) via a C shim to create a VT terminal instance, but displays output using LVGL text area widgets:

```cpp
// Current approach in main/salt_term.cpp
void SaltTerm::add_text(const char *buf) {
    // ...
    for (size_t offset = 0; offset < len; offset += max_len) {
        lv_textarea_add_text(g_output, chunk);  // Simple string append
    }
}
```

This approach has limitations:
- No native ANSI styling support (colors, bold, underline)
- Inefficient for large terminals (no per-cell glyph processing)
- Text area selection conflicts with terminal selection
- Cannot render ` █ ` (two-character cells) properly

---

## Target Architecture

```
┌─────────────────────────────────────────────┐
│            LVGL Display (720×780 px)        │
├─────────────────────────────────────────────┤
│                                             │
│   ┌───────────────────────────────────┐    │
│   │     lv_canvas (draw_buf)         │    │
│   │                                   │    │
│   │   Cell [0][0]  fg=██ bg=░░       │    │
│   │   Cell [0][1]  fg=▌░  bg=░░      │    │
│   │   ...                             │    │
│   │   ┌─────────────┐                 │    │
│   │   │ cursor ███  │                 │    │
│   │   └─────────────┘                 │    │
│   │                                   │    │
│   └───────────────────────────────────┘    │
│                                             │
│  ghostty_terminal + render_state (Zig)     │
└─────────────────────────────────────────────┘
```

---

## Memory Budget (ESP32-S3 Touch LCD 7)

| Component | Size | Notes |
|-----------|------|-------|
| Draw Buffer (RGB565) | ~768 KB | For 80×24 @ 10px font |
| Font Bitmaps | ~64 KB | Glyph bitmaps in RAM |
| Terminal State | ~32 KB | Row iteration buffers |
| **Total** | **~864 KB** | Within 700KB+ SRAM/ROM budget |

**Recommended terminal size: 80 columns × 24 rows with 10px font width.**

---

## Phase 1: Zig Module Changes

### File: `vendor/ghostty/vt-object/vt_shim_root.zig`

Create C ABI shim exposing render state functions:

```zig
//! C ABI shim to expose libghostty-vt rendering functions to C/C++.

const std = @import("std");
const vt = @import("ghostty-vt");

pub const std_options: std.Options = .{
    .page_size_min = 16,
    .page_size_max = 16,
    .allow_stack_tracing = false,
    .log_level = .err,
    .logFn = noopLog,
};

fn noopLog(
    comptime _: std.log.Level,
    comptime _: @TypeOf(.EnumLiteral),
    comptime _: []const u8,
    _: anytype,
) void {}

const alloc = std.heap.c_allocator;

// ============================================================================
// Terminal functions (existing)
// ============================================================================

export fn ghostty_terminal_new(
    allocator: ?*const anyopaque,
    result: *?*anyopaque,
    cols: u16,
    rows: u16,
) callconv(.c) vt.Result {
    _ = allocator;
    if (cols == 0 or rows == 0) {
        result.* = null;
        return .err_invalid_value;
    }

    const wrapper = alloc.create(vt.TerminalWrapper) catch {
        result.* = null;
        return .err_out_of_memory;
    };
    errdefer alloc.destroy(wrapper);

    wrapper.io = vt.TinyIo.init;
    wrapper.terminal = vt.Terminal.init(
        wrapper.io.io(),
        alloc,
        .{ .cols = cols, .rows = rows },
    ) catch {
        result.* = null;
        return .err_out_of_memory;
    };
    wrapper.terminal.flags.shell_redraws_prompt = .false;

    result.* = @ptrCast(wrapper);
    return .ok;
}

export fn ghostty_terminal_free(terminal: ?*anyopaque) callconv(.c) void {
    const wrapper: *vt.TerminalWrapper = @ptrCast(@alignCast(terminal orelse return));
    wrapper.terminal.deinit(alloc);
    alloc.destroy(wrapper);
}

export fn ghostty_terminal_vt_write(
    terminal: ?*anyopaque,
    buf: [*const]const u8,
    len: usize,
) callconv(.c) vt.Result {
    const term: *vt.Terminal = @ptrCast(@alignCast(terminal orelse return));
    return term.vt_write(buf, len);
}

// ============================================================================
// Render state functions - NEW for character cell grid rendering
// ============================================================================

/// Opaque wrapper around the render state C struct.
pub const RenderStateWrapper = extern struct {
    ptr: ?*anyopaque,
};

export fn ghostty_render_state_new(
    allocator: ?*const anyopaque,
    result: *?RenderStateWrapper,
) callconv(.c) vt.Result {
    _ = allocator;
    if (result.* == null) {
        return .err_invalid_value;
    }

    const render_state = alloc.create(vt.RenderState) catch {
        result.* = null;
        return .err_out_of_memory;
    };
    errdefer alloc.destroy(render_state);

    result.* = RenderStateWrapper{ .ptr = @ptrCast(@alignCast(render_state)) };
    return .ok;
}

export fn ghostty_render_state_free(state: ?RenderStateWrapper) callconv(.c) void {
    if (state.ptr == null) return;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    rs.deinit(alloc);
    alloc.destroy(rs);
}

export fn ghostty_render_state_update(
    state: ?RenderStateWrapper,
    terminal: ?*anyopaque,
) callconv(.c) vt.Result {
    if (state.ptr == null) return .err_invalid_value;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    const term: *vt.Terminal = @ptrCast(@alignCast(terminal orelse return));
    return rs.update(term);
}

export fn ghostty_render_state_set_option(
    state: ?RenderStateWrapper,
    option: vt.RenderStateOption,
    value: ?*const anyopaque,
) callconv(.c) vt.Result {
    if (state.ptr == null) return .err_invalid_value;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    return rs.set_option(option, value);
}

export fn ghostty_render_state_get(
    state: ?RenderStateWrapper,
    data: vt.RenderStateData,
    out: ?*anyopaque,
) callconv(.c) vt.Result {
    if (state.ptr == null) return .err_invalid_value;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    return rs.get(data, out);
}

export fn ghostty_render_state_clean(
    state: ?RenderStateWrapper,
) callconv(.c) vt.Result {
    if (state.ptr == null) return .err_invalid_value;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    return rs.clean();
}

// ============================================================================
// Row iteration functions
// ============================================================================

export fn ghostty_render_state_row_iterator_new(
    allocator: ?*const anyopaque,
    result: *?vt.RenderStateRowIterator,
) callconv(.c) vt.Result {
    _ = allocator;
    const iter = alloc.create(vt.RenderStateRowIterator) catch {
        return .err_out_of_memory;
    };
    errdefer alloc.destroy(iter);

    const rs: *vt.RenderState = @ptrCast(state.ptr orelse return);
    result.* = iter;
    return .ok;
}

export fn ghostty_render_state_row_iterator_next_dirty(
    iterator: ?vt.RenderStateRowIterator,
    row_y: *u16,
) callconv(.c) bool {
    if (iterator == null) return false;
    const iter: *vt.RenderStateRowIterator = @ptrCast(@alignCast(iterator orelse return));
    var found = false;
    _ = iter.next_dirty(&found, row_y);
    return found;
}

export fn ghostty_render_state_row_cells_new(
    allocator: ?*const anyopaque,
    result: *?vt.RenderStateRowCells,
) callconv(.c) vt.Result {
    _ = allocator;
    const cells = alloc.create(vt.RenderStateRowCells) catch {
        return .err_out_of_memory;
    };
    errdefer alloc.destroy(cells);

    const iter: *vt.RenderStateRowIterator = @ptrCast(state.ptr orelse return);
    result.* = cells;
    return .ok;
}

export fn ghostty_render_state_row_get(
    iterator: ?vt.RenderStateRowIterator,
    data: vt.RenderStateRowData,
    out: ?*anyopaque,
) callconv(.c) vt.Result {
    if (iterator == null) return .err_invalid_value;
    const iter: *vt.RenderStateRowIterator = @ptrCast(@alignCast(iterator orelse return));
    return iter.get(data, out);
}

export fn ghostty_render_state_row_cells_next(
    cells: ?vt.RenderStateRowCells,
) callconv(.c) bool {
    if (cells == null) return false;
    const c: *vt.RenderStateRowCells = @ptrCast(@alignCast(cells orelse return));
    return c.next();
}

export fn ghostty_render_state_row_get_dirty(
    iterator: ?vt.RenderStateRowIterator,
    out: ?*u16,
) callconv(.c) vt.Result {
    if (iterator == null) return .err_invalid_value;
    const iter: *vt.RenderStateRowIterator = @ptrCast(@alignCast(iterator orelse return));
    var dirty: u16 = 0;
    _ = iter.get_dirty(&dirty, out);
    if (out == null) {
        // We still want to get the value but caller won't use it
        _ = dirty;
    }
    return .ok;
}

// ============================================================================
// Overscan support (for smooth scrolling)
// ============================================================================

export fn ghostty_render_state_get_overscan(
    state: ?RenderStateWrapper,
    out: ??vt.RenderStateOverscan,
) callconv(.c) vt.Result {
    if (state.ptr == null) return .err_invalid_value;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    var overscan: vt.RenderStateOverscan = .{ .above = 0, .below = 0 };
    _ = rs.get_overscan(&overscan);
    if (out == null) {
        // No out provided, ignore result
        return .ok;
    }
    if (!@ptrCast(out.*)) {
        return .err_invalid_value;
    }
    @ptrCast(@alignCast(out.))* = overscan;
    return .ok;
}
```

---

## Phase 2: C Header for Rendering Interface

### File: `vendor/ghostty/include/ghostty/render.h`

```c
#ifndef GHOSTTY_RENDER_H
#define GHOSTTY_RENDER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Enumerations */
typedef enum {
    GHOSTTY_RESULT_OK = 0,
    GHOSTTY_RESULT_ERR_INVALID_VALUE = -1,
    GHOSTTY_RESULT_ERR_OUT_OF_MEMORY = -2,
} GhosttyResult;

typedef enum {
    GHOSTTY_RENDER_STATE_DATA_COLORS = 0,
    GHOSTTY_RENDER_STATE_DATA_CURSOR,
    GHOSTTY_RENDER_STATE_DATA_DIRTY,
    GHOSTTY_RENDER_STATE_DATA_ROW_ITERATOR,
    GHOSTTY_RENDER_STATE_DATA_OVERSCAN,
} GhosttyRenderStateData;

typedef enum {
    GHOSTTY_TERMINAL_OPT_REND_HOLD = 0,
} GhosttyTerminalOption;

/* Opaque structs */
typedef struct { uint32_t r; uint32_t g; uint32_t b; } GhosttyColorRgb;

typedef struct {
    uint8_t flags[4];
} GhosttyStyleFlags;

typedef struct {
    GhosttyColorRgb fg_color;
    GhosttyColorRgb bg_color;
    int bold: 1;
    GhosttyStyleFlags flags;
} GhosttyStyle;

typedef struct {
    GhosttyColorRgb background;
    GhosttyColorRgb foreground;
    GhosttyColorRgb colors[17]; /* Forward-ref palette */
} GhosttyRenderStateColors;

typedef struct {
    uint8_t visible;
    uint8_t viewport_x;
    uint8_t viewport_y;
    GhosttyStyle style;
} GhosttyRenderStateCursor;

typedef struct {
    int16_t above;
    int16_t below;
} GhosttyRenderStateOverscan;

typedef struct {
    uint8_t len; /* Number of graphemes in the cell (0 = empty) */
    uint32_t codepoint; /* First grapheme codepoint */
    uint8_t fg_index;
    uint8_t bg_index;
    GhosttyStyle style;
} GhosttyCell;

typedef struct {
    GhosttyCell cells[]; /* Variable-length array, filled to 0 on end */
} GhosttyRenderStateRowCells;

/* Function pointers (for callback hooks) */
typedef void (*GhosttyTerminalOption)(void);
typedef void (*GhosttyRenderHoldCallback)(void *user_data, bool held);

/* Forward declarations */
extern GhosttyTerminalOption ghostty_terminal_set_opt(GhosttyTerminalOpt *opt);

/* C API exports from Zig */
void ghostty_terminal_vt_write(void *terminal, const uint8_t *buf, size_t len);

GhosttyResult ghostty_render_state_new(void **state_out);
void ghostty_render_state_free(void *state);
GhosttyResult ghostty_render_state_update(void *state, void *terminal);
GhosttyResult ghostty_render_state_get(void *state, GhosttyRenderStateData data, void *out);
GhosttyResult ghostty_render_state_set_opt(void *state, GhosttyTerminalOption opt, void *value);
void ghostty_render_state_clean(void *state);

/* Row iteration */
void ghostty_render_state_row_iterator_new(void *row_iter_out);
bool ghostty_render_state_row_iterator_next_dirty(void *row_iter, uint16_t *row_y);
void ghostty_render_state_row_cells_new(void **cells_out);
GhosttyResult ghostty_render_state_row_get(void *row_iter, GhosttyRenderStateRowData data, void *out);
bool ghostty_render_state_row_cells_next(void *cells);
GhosttyResult ghostty_render_state_row_get_dirty(void *row_iter, uint16_t *dirty);

/* Overscan */
void ghostty_render_state_set_overscan_req(void *state, int16_t above, int16_t below);
void ghostty_render_state_get_overscan(void *state, GhosttyRenderStateOverscan *out);

#ifdef __cplusplus
}
#endif

#endif /* GHOSTTY_RENDER_H */
```

---

## Phase 3: C++ Header for Terminal Renderer

### File: `main/salt_renderer.hpp`

```cpp
#pragma once

#include <lvgl.h>
#include "ghostty/vt.h"  // For render state API
#include "salt_term.hpp"

namespace salt {
namespace term {

/**
 * Forward reference color to resolve against the terminal's forward-ref palette.
 */
class ForwardRefColor : public ColorIndex {
public:
    explicit ForwardRefColor(uint8_t palette_index)
        : ColorIndex(palette_index) {}
};

/**
 * Background opacity style - " █ " cells with semi-transparent foreground.
 */
class CellBackgroundOpacity : public ColorIndex {
public:
    int16_t opacity = 0;
    explicit CellBackgroundOpacity(uint8_t palette_index, int16_t op)
        : ColorIndex(palette_index), opacity(op) {}
};

/**
 * Terminal renderer that converts ghostty-vt's render state to LVGL draw operations.
 */
class TerminalRenderer {
public:
    /**
     * Create a terminal renderer for a fixed grid size.
     */
    TerminalRenderer(uint16_t cols, uint16_t rows);

    /**
     * Destroy the renderer and free resources.
     */
    ~TerminalRenderer();

    /**
     * Render the current frame to LVGL using the provided display.
     */
    void render(lv_display_t *display, lv_draw_layer_dsc_t *dscr);

    /**
     * Set the callback for when a synchronized-output hold begins.
     */
    void set_hold_callback(GhosttyRenderHoldCallback cb, void *user_ctx);

private:
    uint16_t cols_;
    uint16_t rows_;

    lv_draw_buf_t *draw_buf_;
    lv_obj_t *canvas_;

    GhosttyTerminalOption hold_cb_;
    void *hold_user_ctx_;

    /**
     * Resolve a cell's foreground color to RGB565.
     */
    lv_color32_t resolve_fg(GhosttyCell &cell, const GhosttyRenderStateColors &colors);

    /**
     * Resolve a cell's background color to RGB565.
     */
    lv_color32_t resolve_bg(const GhosttyRenderStateColors &colors);

    /**
     * Render an empty (space) cell at position (x, y).
     */
    void render_empty_cell(lv_draw_layer_dsc_t *dscr, int32_t x, int32_t y,
                           lv_color32_t bg);

    /**
     * Render a filled ( █ ) cell with optional semi-transparent foreground.
     */
    void render_filled_cell(lv_draw_layer_dsc_t *dscr, int32_t x, int32_t y,
                            lv_color32_t fg, lv_color32_t bg);

    /**
     * Render a regular character cell with glyph bitmap.
     */
    void render_char_cell(lv_draw_layer_dsc_t *dscr, int32_t x, int32_t y,
                          const char codepoint, uint8_t fg_index,
                          lv_color32_t bg);

    /**
     * Draw the cursor at the given viewport position.
     */
    void render_cursor(lv_draw_layer_dsc_t *dscr, int32_t x, int32_t y,
                       const GhosttyRenderStateCursor &cursor, bool blink_state);

    // Font dimensions (set during construction)
    lv_font_t *font_;
    int32_t font_w_, font_h_;
};

} /* namespace term */
} /* namespace salt */

#endif /* SALT_RENDERER_HPP */
```

---

## Phase 4: C++ Renderer Implementation

### File: `main/salt_renderer.cpp`

```cpp
/**
 * Terminal renderer implementation using LVGL draw API.
 */

#include "salt_renderer.hpp"
#include "esp_lvgl_adapter.h"
#include <string.h>

using namespace salt;
using namespace term;

TerminalRenderer::TerminalRenderer(uint16_t cols, uint16_t rows)
    : cols_(cols), rows_(rows), draw_buf_(nullptr), hold_cb_(nullptr), hold_user_ctx_(nullptr)
{
    // Initialize LVGL if not already done
    if (!lv_init()) {
        throw std::runtime_error("Failed to init LVGL");
    }

    // Create a canvas for the terminal content
    uint32_t width = cols_ * font_w_;
    uint32_t height = rows_ * font_h_;

    draw_buf_ = lv_draw_buf_create(width, height, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
    if (!draw_buf_) {
        throw std::runtime_error("Failed to create LVGL draw buffer");
    }

    canvas_ = lv_canvas_create(nullptr);
    if (!canvas_) {
        throw std::runtime_error("Failed to create LVGL canvas");
    }
    lv_canvas_set_draw_buf(canvas_, draw_buf_);
    lv_obj_t *screen = lv_screen_active();
    lv_obj_add(canvas_, screen, NULL);

    // Initialize font
    font_ = &source_code_pro_16;  // Use the source code pro font already defined
    font_w_ = lv_font_get_glyph_width(font_, 'A', nullptr);
    font_h_ = lv_font_get_height(font_);
}

TerminalRenderer::~TerminalRenderer() {
    if (canvas_) {
        lv_obj_del(canvas_);
        canvas_ = nullptr;
    }
    if (draw_buf_) {
        lv_draw_buf_destroy(draw_buf_);
        draw_buf_ = nullptr;
    }
}

void TerminalRenderer::render(lv_display_t *display, lv_draw_layer_dsc_t *dscr) {
    // Get render state
    GhosttyRenderStateColors colors;
    GhosttyResult res = ghostty_render_state_get(render_state_, GHOSTTY_RENDER_STATE_DATA_COLORS, &colors);

    if (res != GHOSTTY_RESULT_OK) {
        ESP_LOGE(TAG, "Failed to get render state colors");
        return;
    }

    // Get cursor state
    GhosttyRenderStateCursor cursor;
    res = ghostty_render_state_get(render_state_, GHOSTTY_RENDER_STATE_DATA_CURSOR, &cursor);

    // Clear the entire terminal area (background)
    uint32_t width = cols_ * font_w_;
    uint32_t height = rows_ * font_h_;
    lv_area_t clear_area = {0, 0, width - 1, height - 1};

    int32_t x = 0, y = 0;
    lv_draw_rect(dscr, &clear_area, colors.background, LV_OPA_TRANSP, true);

    // Iterate over dirty rows only
    uint16_t row_y = 0;
    while (ghostty_render_state_row_iterator_next_dirty(row_iter_, &row_y)) {
        GhosttyRenderStateRowCells cells;
        res = ghostty_render_state_row_cells_new(&cells_out_, &cells);

        // Get cell data
        uint16_t col_x = 0;
        while (ghostty_render_state_row_cells_next(cells) && col_x < cols_) {
            GhosttyCell &cell = cells[col_x];

            // Skip empty cells (space = 0 length)
            if (cell.len == 0) {
                render_empty_cell(dscr, x + col_x * font_w_, y + row_y * font_h_, colors.background);
            } else {
                // Get codepoint for rendering (first grapheme)
                const char codepoint = static_cast<char>(cell.codepoint);

                // Resolve background
                lv_color32_t bg = resolve_bg(colors);

                if (cell.len > 1 || cell.style.bold == true) {
                    render_filled_cell(dscr, x + col_x * font_w_, y + row_y * font_h_,
                                       resolve_fg(colors), bg);
                } else {
                    render_char_cell(dscr, x + col_x * font_w_, y + row_y * font_h_,
                                     codepoint, cell.fg_index, bg);
                }

                // Underline/strikethrough logic (if supported)
                if (cell.style.underline) {
                    lv_draw_line(dscr, x + col_x * font_w_,
                                  y + row_y * font_h_ + font_h_ - 1,
                                  x + (col_x + 1) * font_w_,
                                  y + row_y * font_h_ + font_h_ - 1);
                }

                if (cell.style.strikethrough) {
                    lv_draw_line(dscr, x + col_x * font_w_,
                                  y + row_y * font_h_ + font_h_ / 2,
                                  x + (col_x + 1) * font_w_,
                                  y + row_y * font_h_ + font_h_ / 2);
                }
            }
        }
    }

    // Draw cursor if visible
    if (cursor.visible && !ghostty_render_state_data_.blink()) {
        render_cursor(dscr, x + cursor.viewport_x * font_w_, y + cursor.viewport_y * font_h_,
                      cursor.style, ghostty_cursor_blinking());
    }

    ghostty_render_state_clean(render_state_);
}
```

---

## Phase 5: Integration with Existing Code

### Modify: `main/salt_term.cpp`

Replace the text area approach with cell-based rendering:

```cpp
class SaltTerm {
public:
    // ... existing callback setup ...

    void add_text(const char *buf) {
        if (callback_ != nullptr) {
            (*callback_)(buf, strlen(buf));
        } else {
            terminal_vt_write(terminal_, reinterpret_cast<const uint8_t*>(buf), strlen(buf));
        }
    }

private:
    void render_frame() {
        if (!renderer_) return;

        // Create LVGL draw layer for the canvas
        lv_draw_layer_dsc_t dscr;
        lv_draw_layer_init(&dscr, display_, 0, nullptr, true);

        // Pass this layer to TerminalRenderer::render()
        renderer_->render(display_, &dscr);
    }

    void set_on_screen(bool isOnScreen) {
        if (isOnScreen) {
            esp_lvgl_adapt_lock();
            lv_obj_add_flag(canvas_, LV_OBJ_FLAG_HIDDEN); // Show terminal
            esp_lvgl_adapt_unlock();
            render_frame();
        } else {
            esp_lvgl_adapt_lock();
            lv_obj_clear_flag(canvas_, LV_OBJ_FLAG_HIDDEN); // Hide terminal
            esp_lvgl_adapt_unlock();
        }
    }
};

// Callback for synchronized output hold
static void on_render_hold(GhosttyTerminal *terminal, void *user_ctx, bool held) {
    if (held) {
        static TermRenderer *renderer = nullptr;
        // Capture render state - terminal will be stable during the hold
        renderer = user_ctx;
        if (renderer_) {
            lv_draw_layer_dsc_t dscr;
            renderer_->render(display_, &dscr);
        }
    }
}

// Setup in constructor:
SaltTerm::SaltTerm() : terminal_(nullptr) {
    esp_err_t err = ghostty_terminal_new(nullptr, reinterpret_cast<void**>(terminal_), 80, 24);

    // Create renderer with fixed grid size (160x50 for better detail)
    renderer_ = new TermRenderer(160, 50);

    esp_err_t err = ghostty_terminal_set_opt(terminal_, GHOSTTY_TERMINAL_OPT_RENDER_HOLD, on_render_hold);
}

void SaltTerm::on_timer() {
    if (terminal_ && renderer_) {
        // Create render state and update from terminal
        void *state;
        err = ghostty_render_state_new(&state);

        if (err == GHOSTTY_RESULT_OK) {
            err = ghostty_render_state_update(state, terminal_);

            if (err == GHOSTTY_RESULT_OK) {
                lv_draw_layer_dsc_t dscr;
                lv_draw_layer_init(&dscr, display_, 0, nullptr, true);
                renderer_->render(display_, &dscr);
                ghostty_render_state_clean(state);
            }
        }
    }
}
```

---

## Phase 6: Build Configuration Updates

### File: `main/CMakeLists.txt`

Update to include the new rendering code and link dependencies.

### File: `vendor/ghostty/vt-object/build.zig`

Add necessary flags for render state features (already included via vt_features option):

```zig
const vt_features = b.option(
    []const u8,
    "vt-features",
    "Comma-separated libghostty-vt feature modifications"
) orelse "-all,+render-state,+grid-introspection";
```

---

## Key Implementation Details

### Cell Rendering Logic

| Style Flag | LVGL Operation |
|------------|----------------|
| None | Default rendering |
| `GHOSTTY_STYLE_FLAG_BOLD` | Increase draw opacity (e.g., 1.0 vs 0.7) |
| `GHOSTTY_STYLE_FLAG_ITALIC` | Load italic glyph variant if available |
| `GHOSTTY_STYLE_FLAG_UNDERLINE` | Draw a line under character using `lv_draw_line()` |
| `GHOSTTY_STYLE_FLAG_STRIKETHROUGH` | Draw horizontal line through center of char |
| `GHOSTTY_STYLE_FLAG_BLINK` | Toggle blink every N frames (track in render loop) |

### Font Selection & Loading

For terminal text:
- Use a monospaced bitmap font (not TrueType with hinting)
- Recommended size: 8x14, 10x20, or 16x32 pixels per character
- Current project uses `source_code_pro` but it's CRLF-trimmed

**Font options:**
1. Convert existing font to TrueTypeC/RLE-compressed bitmap format
2. Load glyph bitmaps directly as RAM arrays (more complex but flexible)

### Color Resolution

Ghostty uses 1-16 forward-ref color table + true-color:

```cpp
lv_color32_t TerminalRenderer::resolve_fg(GhosttyCell &cell, const GhosttyRenderStateColors &colors) {
    lv_color32_t rgb = colors.colors[cell.fg_index].rgb;

    if (cell.is_truecolor) {
        // Map RGB888 to RGB565 or RGB8888
        return map_rgb_to_format(rgb, LV_COLOR_FORMAT_RGB565);
    } else {
        // 8/256 color: scale to palette index 0-15
        uint8_t idx = (rgb.g * 17) >> 8;
        return colors.colors[idx];
    }
}
```

---

## Summary

This integration plan replaces the text-area overlay approach with a true character-cell grid renderer that:
1. Captures ghostty's render state via Zig C exports
2. Iterates only dirty rows using ghostty's dirty tracking
3. Renders each cell using LVGL draw primitives (`lv_fill_rect`, `lv_draw_char`, etc.)
4. Supports cursor, underline, and strikethrough styles (color/bold deferred)
5. Fits comfortably in ESP32-S3 memory (80x24 @ 10px font = ~768KB draw buffer)
