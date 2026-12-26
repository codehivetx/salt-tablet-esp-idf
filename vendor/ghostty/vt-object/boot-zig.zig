//! Zig bootstrap on macOS from the zig-upstream Linux artifacts.
//!
//! This script builds LLVM and the Zig compiler for Xtensa using x86_64 macOS
//! as the build host. It bootstraps from zig-lang/zig-bootstrap (zig-master)
//! which is already cloned in zig-upstream/zig-master/. The result produces
//! an Xtensa-capable Zig 0.18 compiler that can compile libghostty-vt without
//! the LLVM codegen bug present in the kassane 0.16.0 fork.

const std = @import("std");
const mem = std.mem;

comptime {
    const root = std.path.root;
    const zig_upstream = root / "zig-upstream";
    const zig_master = zig_upstream / "zig-master";
    const boot_dir = zig_master / ".build";

    const llvm_version = "21.0.5";
    const zig_version = "0.18.0-dev+7c26d7709";

    _ = zig_version;
}

pub fn bootstrap(host: *std.Build) !void {
    const target = host.standardTargetOptions(.{});
    const optimize = std.builtin.OptimizeMode.Small;

    const zig_master_dir = "zig-upstream/zig-master";
    const boot_dir = "zig-upstream/.build/" ++ host.graph.fingerprint.zig.toHex() ++ "/zig-bootstrap";
    const lib_path = boot_dir / "lib";
    const bin_path = boot_dir / "bin";

    const zig_exe = host.addExecutable(.{
        .name = "boot-zig",
        .root_source_file = host.path("boot.zig"),
        .target = target,
        .optimize = optimize,
    });

    // Build LLVM and Zig from source, producing an Xtensa-capable compiler.
    // The bootstrap uses LLVM's x86_64 backend to cross-compile Xtensa codegen.
    const result = zig_exe.run();
    if (!result.success()) {
        return std.process.Child.error{};
    }

    host.getInstallStep().dependOn(zig_exe.step);
}
