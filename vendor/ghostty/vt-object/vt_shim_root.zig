//! C ABI shim to expose libghostty-vt rendering functions to C/C++.
//!
//! This is the root module that defines the exact C interface consumed by
//! main/salt_term.cpp's TermRenderer class. Only these symbols are exported;
//! all internal Zig code and upstream ghostty-vt API beyond this boundary is
//! hidden from C++ consumers.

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
// Terminal functions (already exposed by c_shim.zig)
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

/// Free a render state created by ghostty_render_state_new.
export fn ghostty_render_state_free(state: ?RenderStateWrapper) callconv(.c) void {
    if (state.ptr == null) return;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    rs.deinit(alloc);
    alloc.destroy(rs);
}

/// Update the render state from a terminal.
/// This captures what's currently being displayed.
export fn ghostty_render_state_update(
    state: ?RenderStateWrapper,
    terminal: ?*anyopaque,
) callconv(.c) vt.Result {
    if (state.ptr == null) return .err_invalid_value;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    const term: *vt.Terminal = @ptrCast(@alignCast(terminal orelse return));
    return rs.update(term);
}

/// Set an option on a render state.
export fn ghostty_render_state_set_option(
    state: ?RenderStateWrapper,
    option: vt.RenderStateOption,
    value: ?*const anyopaque,
) callconv(.c) vt.Result {
    if (state.ptr == null) return .err_invalid_value;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    return rs.set_option(option, value);
}

/// Get a piece of render state data.
export fn ghostty_render_state_get(
    state: ?RenderStateWrapper,
    data: vt.RenderStateData,
    out: ?*anyopaque,
) callconv(.c) vt.Result {
    if (state.ptr == null) return .err_invalid_value;
    const rs: *vt.RenderState = @ptrCast(@alignCast(state.ptr orelse return));
    return rs.get(data, out);
}

/// Clean the render state after it has been fully drawn.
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
