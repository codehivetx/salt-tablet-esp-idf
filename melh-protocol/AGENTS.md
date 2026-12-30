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
- `apps/melh-client/`, `apps/melh-server/` — executable entry points.
- `tests/unit/` — per-library unit tests.
- `tests/threaded/` — integration test that links both client and server.
- `build/`, `out/` — generated; ignored by `.gitignore`; do not hand-edit.

## Build and verification

No ESP-IDF environment is needed:

- `cmake -S . -B build`
- `cmake --build build`
- `ctest --test-dir build --output-on-failure`

Use this directory's own `build/`, not the parent ESP-IDF `build/`. Tests are enabled by default via `include(CTest)`; disable with `-DBUILD_TESTING=OFF`.

The checked-in `.cpp`/`.hpp` files are comment-only placeholders. Configure succeeds, but linking and CTest fail until `main()` and test bodies are implemented.

## CMake conventions

- C++17 is required; keep `CMAKE_CXX_STANDARD` and target compile features consistent.
- libmodbus is discovered through PkgConfig (`PkgConfig::LIBMODBUS`, minimum 3.2.0); link the imported target instead of raw `${LIBMODBUS_*}` variables.
- Libraries are `melh_common`, `melh_client`, `melh_server`, with aliases `melh::common`, `melh::client`, `melh::server`. Prefer the aliases when linking.
- `melh_client` and `melh_server` link `melh::common` publicly; the threaded test links both `melh::client` and `melh::server` plus `Threads::Threads`.
- Public headers come from `include/` via `PUBLIC` `target_include_directories` using `BUILD_INTERFACE` / `INSTALL_INTERFACE`; do not hardcode machine-specific paths.
- Add every new source or header to the nearest `CMakeLists.txt`. Keep target names stable: `melh-client`, `melh-server`, and the `melh-*-tests` / `melh-threaded-test` executables.

## Code conventions

- Headers are `.hpp` under `include/melh/<component>/`; implementations are `.cpp` under `src/<component>/`.
- Keep declarations in headers and definitions in sources; avoid variables with static storage in headers.
- Every new file carries `SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC` and `SPDX-License-Identifier: Apache-2.0` in the appropriate comment syntax.
- Match existing naming and directory structure; do not add generated build output to source control.
- Do not commit changes unless explicitly asked.

## Protocol review notes

Melħ is no longer based on Modbus; it is a custom RS-485 packet protocol. When reviewing or changing `doc/MELĦ-PROTOCOL.md` or `include/melh/common/melh_common.hpp`, keep these constraints in mind:

- Keep the doc and wire/header definition in sync. Define one canonical on-wire layout (field sizes, offsets, endianness) for magic, version, total size, checksum, source/target IDs, packet type, operand, sequence counters, ports, and payload offset. Current doc/header drift (128-bit vs 32-bit GUIDs, 16/32/64-bit field mismatches, payload offset, and the `sizeof(PacketHeader)` assert/message) must be resolved before implementation.
- State byte order explicitly. The doc says integers are little-endian; diagrams and numeric constants must agree on on-wire byte order. Prefer explicit encode/decode over raw struct casts for wire I/O.
- Define packet validation and framing: minimum/maximum total size, magic/version checks, allowed packet types, padding/reserved-byte rules, payload length (`totalSize - headerSize`), and handling of truncated/oversized/invalid packets.
- Define checksum details: algorithm (e.g. CRC-16 variant), polynomial/init/final-xor/reflection, bytes covered, whether checksum field is zeroed during calculation, and checksum field width/endianness.
- Remove stale/contradictory control-message text. The fixed packet header + payload model must match packet-type names/values (`a/n` vs `D/N`, confirm/resend wording) and the intended control/data semantics.
- Make the reliability model concrete. Specify where the per-packet sequence number lives, what `sendMax/sendAck/recvMax/recvOoo` mean, initial sequence value, sequence width/wraparound behavior, and whether sequencing is per peer pair or per stream/port pair.
- Streams are called reliable but several control messages are described as unreliable. If open/close/ack/nack can be lost, define retries/timeouts, idempotency/duplicate handling, retransmit limits, ring-buffer/window size, overflow behavior, and dead-peer handling.
- Define open/close/port lifecycle: who allocates ports, collision rules, duplicate/lost `o/O/c/C` handling, whether close drains outstanding unacked data, error reporting format, and whether either side may close.
- Define RS-485 bus arbitration/turn-taking. For single-drop and future multidrop use, specify who may transmit when to avoid collisions; do not assume peer-initiated sends without a defined rule.
- Define payload conventions: UTF-8 validation, string termination/length rules for `o/O` payloads, max payload/MTU, and any service-name/discovery rules.
- Keep `melh_common.hpp` wire-safe: types must match the chosen spec widths, avoid layout surprises, and document ownership/preconditions for `alloc/free/clear/calculateChecksum/isValidChecksum`.

## Review guidance

Before flagging an issue, check the relevant `CMakeLists.txt` for target/link wiring and confirm new files are actually added to a target. Prefer concrete build/CTest failures over style preferences.
