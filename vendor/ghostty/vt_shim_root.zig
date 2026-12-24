//! Root source for probing upstream C API exports (@export(&c.<fn>, ...)).
//!
//! Sits at vendor/ghostty/ so upstream files under ghostty/src/ (imported as
//! file imports within this module) resolve their relative @import paths
//! without escaping the module root directory. Used with:
//!   sh build-libghostty-vt-esp32s3.sh -- -Dshim-root=../vt_shim_root.zig -Dc-abi

const shim = @import("vt-object/c_shim_probe.zig");

pub const std_options = shim.std_options;
pub const panic = shim.panic;

comptime {
    _ = shim;
}
