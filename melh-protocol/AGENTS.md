<!--
  SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
  SPDX-License-Identifier: Apache-2.0
-->

# AGENTS.md

## Project

Standalone C++17 CMake project for the melħ protocol: an RS-485-based reliable stream transport and application-services library with client and server halves. It is independent of the parent ESP-IDF firmware build and uses plain CMake/CTest.

## Layout

- `include/melh/common/`, `src/common/` — code shared by client and server.
- `include/melh/client/`, `src/client/` — client library.
- `include/melh/server/`, `src/server/` — server library.
- `include/melh/host/`, `src/host/` — host implementation (USB transport)
- `apps/melh-client/`, `apps/melh-server/` — executable entry points.
- `tests/unit/` — per-library unit tests.
- `tests/threaded/` — integration test that links both client and server, with ScrambledHalfDuplexTransport for half-duplex collision simulation.
- `build/`, `out/` — generated; ignored by `.gitignore`; do not hand-edit.

## Build and verification

No ESP-IDF environment is needed:

- `cmake -S . -B build`
- `cmake --build build`
- `ctest --test-dir build --output-on-failure`

Use this directory's own `build/`, not the parent ESP-IDF `build/`. Tests are enabled by default via `include(CTest)`; disable with `-DBUILD_TESTING=OFF`.

The tree currently has the shared packet header/checksum implementation, executable entry points, a common unit test, an implemented threaded test with client/server data validation, and a ScrambledHalfDuplexTransport class for simulating half-duplex collision behavior; most client/server protocol logic and tests are still placeholders/TODOs.

## CMake conventions

- C++17 is required; keep `CMAKE_CXX_STANDARD` and target compile features consistent.
- libusb-1.0 is discovered through PkgConfig (`PkgConfig::LIBUSB`, minimum 1.0.0); link the imported target instead of raw `${LIBUSB_*}` variables.
- GTest is discovered with `find_package(GTest REQUIRED)`. Unit tests link `GTest::gtest_main` including threaded test.
- Libraries are `melh_common`, `melh_client`, `melh_server`, with aliases `melh::common`, `melh::client`, `melh::server`. Prefer the aliases when linking.
- All three libraries link `Threads::Threads` publicly. `melh_client` and `melh_server` also link `melh::common` and `PkgConfig::LIBUSB` publicly; the threaded test links `melh::client`, `melh::server`, and `Threads::Threads`.
- Add `src/host/usbtransport.cpp` to the host target and ensure `include/melh/host/melh_usbtransport.hpp` is included in public headers
- Public headers come from `include/` via `PUBLIC` `target_include_directories` using `BUILD_INTERFACE` / `INSTALL_INTERFACE`; do not hardcode machine-specific paths.
- Add every new source or header to the nearest `CMakeLists.txt`. Keep target names stable: `melh-connect`, `melh-service`, `melh-common-unit-tests`, `melh-client-unit-tests`, `melh-server-unit-tests`, and `melh-threaded-test`.

## Code conventions

- Headers are `.hpp` under `include/melh/<component>/`; implementations are `.cpp` under `src/<component>/`.
- Keep declarations in headers and definitions in sources; avoid variables with static storage in headers.
- Every new file carries `SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC` and `SPDX-License-Identifier: Apache-2.0` in the appropriate comment syntax.
- Match existing naming and directory structure; do not add generated build output to source control.
- Do not commit changes unless explicitly asked.

### Threading conventions

- Use `std::mutex` for synchronization of shared state (e.g., packet queues).
- Protect critical sections with `std::lock_guard<std::mutex>` or `std::unique_lock`.
- For half-duplex collision scenarios, use XOR resolution when both sides transmit simultaneously.

## Protocol review notes

Melħ is a custom RS-485 packet protocol, not Modbus. `doc/MELĦ-PROTOCOL.md` and `include/melh/common/melh_common.hpp` currently agree on a 64-byte little-endian header:

- `+00`: cookie `12 48 1F CA` (`MELH_DATA = 0xCA1F4812`) and version `01 00 00 00` (`MELH_VERS = 0x00000001`).
- `+08`: `totalSize` and `packetChecksum`.
- `+10`: `sourceMaddr`, `targetMaddr`, `packetOperand` (`vv`), `sendMax`.
- `+20`: `sendAck`, `recvMax`, `recvOoo`, `seqNum`.
- `+30`: `srcPort`, `destPort`, `err`, `packetType`, `pad[7]` (zero).
- `+40`: data area; payload length is `totalSize - 64`.

When reviewing or changing the protocol:

- `12 48 1F CA` is called a cookie. That's the term we are using for this.
- Keep `doc/MELĦ-PROTOCOL.md`, `include/melh/common/melh_common.hpp`, and `src/common/common.cpp` in sync on field widths, offsets, constants, and packet-type names (`d/i/p/P/D/N/c/C/o/O`).
- All integers are little-endian. Diagrams and numeric constants must agree on on-wire byte order; prefer explicit encode/decode over raw struct casts when portability matters.
- Validate `totalSize >= 64`, cookie/version, allowed packet types, reserved/pad bytes, checksum, and handling of truncated or oversized packets.
- The checksum is currently a placeholder (`0xBAD1BAD2` written and checked). Before relying on CRC validation, implement the real CRC and define algorithm, coverage, zeroing, field width, and endianness.
- Keep control/payload wording consistent: `vv` is `packetOperand`; `str` is a UTF-8 string payload in the data area with a trailing null where specified.
- Make reliability semantics concrete before extending the implementation: sequence scope/start/wraparound, meaning of `sendMax/sendAck/recvMax/recvOoo`, ring-buffer/window size, ACK/NACK timeouts, retransmit limits, duplicate handling, and behavior when open/close/ack/nack messages are lost.
- Define RS-485 bus arbitration/turn-taking for single-drop and multidrop use; do not assume arbitrary peer-initiated sends without a rule.
- Define open/close/port lifecycle: who allocates ports, collision rules, duplicate/lost `o/O/c/C` handling, whether close drains outstanding unacked data, error reporting format, and whether either side may close.
- Keep `PacketHeader` APIs safe: `alloc(dataSize)` allocates `sizeof(PacketHeader) + dataSize`; `clear(newTotalSize)` must zero all `newTotalSize` bytes before initializing fields; `calculateChecksum()` and `isValidChecksum()` operate over `totalSize` bytes.

## Review guidance

Before flagging an issue, check the relevant `CMakeLists.txt` for target/link wiring and confirm new files are actually added to a target. Prefer concrete build/CTest failures over style preferences.
