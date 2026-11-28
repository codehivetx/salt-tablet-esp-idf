<!--
  SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
  SPDX-License-Identifier: Apache-2.0
-->

# AGENTS.md

## Project

Standalone C++17 CMake project for the melħ protocol: a Modbus-based stream transit and application-services library with client and server halves. It is independent of the parent ESP-IDF firmware build and uses plain CMake/CTest.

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

When reviewing or changing `doc/MELĦ-PROTOCOL.md`, keep these Modbus constraints in mind:

- Modbus function codes with the high bit set, `0x80–0xFF`, are exception-response codes. Melħ should not define normal application functions as `0xF0`, `0xF1`, or reserve `0xF2–0xFF` unless the document explicitly declares Melħ non-conformant with standard Modbus. Prefer legal user-defined function-code ranges such as `0x41–0x48` or `0x64–0x6E`.
- Modbus RTU is master/slave on serial links: only the master may initiate transactions; slaves respond. Melħ must define which side is the Modbus master and how every ACK, NACK, stream packet, open, close, and discovery message is initiated. If both endpoints need to initiate independently, either use polling/piggybacking or acknowledge that Melħ is a custom RS-485 protocol inspired by Modbus rather than interoperable Modbus.
- Modbus RTU PDU size is at most 253 bytes and the RS-485 ADU is at most 256 bytes. Melħ must define exact F0/F1 PDU layouts, field widths, UUID representation, sequence-number width, endianness, UTF-8 string rules, and maximum payload sizes.
- Modbus encodes multi-byte addresses and data big-endian. Melħ should state whether its ports, sequence numbers, integers, and UUID representation follow that convention.
- Standard Modbus exception responses are `function + 0x80` plus a one-byte exception code. Melħ application errors in the F0 `err` field should be a separate namespace and should not replace Modbus protocol-level exception handling.
- The reliability mechanism needs precise semantics: cumulative ACK vs selective ACK vs NACK lists, initial sequence number, sequence width, per-stream vs per-peer sequence numbering, duplicate suppression, ring-buffer size, overflow behavior, retransmission timeout, retry limits, and wraparound behavior.
- Open/close and stream lifecycle need explicit state machines, including duplicate open/close handling, lost acknowledgement handling, port allocation ownership, close with outstanding unacked data, and whether either side or only the opener may close.
- Discovery/broadcast needs care. Standard Modbus RTU broadcast address `0` must not receive responses. Discovery by broadcast would be non-conformant unless explicitly documented; unicast enumeration is safer.
- UUIDs are identifiers, not authentication. Modbus has no built-in security, so Melħ should document its trust model and avoid implying that UUIDs provide security.
- Because F0 control messages are described as unreliable, any reliability guarantee that depends on ACK/NACK/open/close messages requires timers, retries, and deterministic duplicate handling.

## Review guidance

Before flagging an issue, check the relevant `CMakeLists.txt` for target/link wiring and confirm new files are actually added to a target. Prefer concrete build/CTest failures over style preferences.
