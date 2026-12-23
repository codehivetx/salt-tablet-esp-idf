const std = @import("std");

/// Emit the libghostty-vt C API as a single object for ESP-IDF to link.
///
/// ESP-IDF links this object directly (Uzaaft/libghostty-esp32 pattern) rather
/// than a standalone static archive with bundled compiler-rt/ubsan-rt, which
/// is not link-complete on Xtensa.
pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});
    const vt_features = b.option(
        []const u8,
        "vt-features",
        "Comma-separated libghostty-vt feature modifications (e.g. -all)",
    ) orelse "-all";

    const ghostty = b.dependency("ghostty", .{
        .target = target,
        .optimize = optimize,
        .simd = false,
        .@"vt-features" = vt_features,
    });

    const root = b.createModule(.{
        .root_source_file = b.path("c_shim.zig"),
        .target = target,
        .optimize = optimize,
        .link_libc = true,
        .pic = false,
    });
    root.addImport("ghostty-vt", ghostty.module("ghostty-vt"));

    const obj = b.addObject(.{
        .name = "ghostty-vt",
        .root_module = root,
    });

    b.getInstallStep().dependOn(
        &b.addInstallFile(obj.getEmittedBin(), "lib/libghostty-vt.o").step,
    );
}
