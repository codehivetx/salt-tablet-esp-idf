//! Minimal C-ABI shim over the `ghostty-vt` Zig module for ESP32-S3.
//!
//! ESP-IDF links the resulting object directly. Only the symbols consumed by
//! the application are exported; going through the Zig module (instead of the
//! upstream C API implementation) avoids Xtensa LLVM backend traps under
//! Espressif Zig 0.16.0-xtensa.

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

pub const panic = std.debug.FullPanic(tinyPanic);

fn tinyPanic(_: []const u8, _: ?usize) noreturn {
    @trap();
}

const alloc = std.heap.c_allocator;

const Wrapper = struct {
    io: vt.TinyIo,
    terminal: vt.Terminal,
    /// Persistent VT stream so escape sequences split across writes work.
    stream: vt.TerminalStream,
};

const Result = enum(c_int) {
    success = 0,
    out_of_memory = -1,
    invalid_value = -2,
};

export fn ghostty_terminal_new(
    allocator: ?*const anyopaque,
    result: *?*anyopaque,
    cols: u16,
    rows: u16,
) callconv(.c) Result {
    _ = allocator;
    if (cols == 0 or rows == 0) {
        result.* = null;
        return .invalid_value;
    }

    const wrapper = alloc.create(Wrapper) catch {
        result.* = null;
        return .out_of_memory;
    };
    errdefer alloc.destroy(wrapper);

    wrapper.io = vt.TinyIo.init;
    wrapper.terminal = vt.Terminal.init(
        wrapper.io.io(),
        alloc,
        .{ .cols = cols, .rows = rows },
    ) catch {
        result.* = null;
        return .out_of_memory;
    };
    errdefer wrapper.terminal.deinit(alloc);
    wrapper.terminal.flags.shell_redraws_prompt = .false;

    wrapper.stream = vt.TerminalStream.init(.{
        .allocator = alloc,
        .handler = wrapper.terminal.vtHandler(),
    });

    result.* = @ptrCast(wrapper);
    return .success;
}

export fn ghostty_terminal_free(terminal: ?*anyopaque) callconv(.c) void {
    const wrapper: *Wrapper = @ptrCast(@alignCast(terminal orelse return));
    wrapper.stream.deinit();
    wrapper.terminal.deinit(alloc);
    alloc.destroy(wrapper);
}

export fn ghostty_terminal_vt_write(
    terminal: ?*anyopaque,
    data: ?[*]const u8,
    len: usize,
) callconv(.c) void {
    const wrapper: *Wrapper = @ptrCast(@alignCast(terminal orelse return));
    if (len == 0) return;
    const ptr = data orelse return;
    wrapper.stream.nextSlice(ptr[0..len]);
}
