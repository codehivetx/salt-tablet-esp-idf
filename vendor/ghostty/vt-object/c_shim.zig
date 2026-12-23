//! Minimal C-ABI shim over the `ghostty-vt` Zig module for ESP32-S3.
//!
//! ESP-IDF links the resulting object directly. Only the symbols consumed by
//! main/salt_term.cpp are exported; this avoids pulling in the full C API
//! surface (notably f64 color helpers) that trips the Xtensa LLVM backend.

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
    wrapper.terminal.flags.shell_redraws_prompt = .false;

    result.* = @ptrCast(wrapper);
    return .success;
}

export fn ghostty_terminal_free(terminal: ?*anyopaque) callconv(.c) void {
    const wrapper: *Wrapper = @ptrCast(@alignCast(terminal orelse return));
    wrapper.terminal.deinit(alloc);
    alloc.destroy(wrapper);
}
