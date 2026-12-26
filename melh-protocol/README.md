<!--
  SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
  SPDX-License-Identifier: Apache-2.0
-->

# melħ-protocol

A [RS-485](https://en.wikipedia.org/wiki/RS-485)-based protocol providing reliable stream transit and application services.  C++.

## Docs

See [MELĦ-PROTOCOL.md](./doc/MELĦ-PROTOCOL.md) for docs

## Dependencies

- On the client (device) side, uses esp32's uart - see parent directory

- On the server (host) side, we are using [libusb](https://libusb.org)

- for tests, we use [gtest](https://google.github.io/googletest/)

- need CRC-32 - this is still TBD.  The ESP-32 seems to have some hardware implementation.

### Homebrew (mac)

```sh
brew install libusb googletest
# maybe: crc32c
```

### Fedora

```sh
sudo dnf install pkg-config cmake libusb1-devel gtest-devel
# maybe: google-crc32c-devel
```

### Ubuntu

```sh
sudo apt-get install pkg-config cmake libusb-1.0-0-dev libgtest-dev
# maybe:  libcrcutil-dev
```

## Build

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## The name

[melħ](https://wiktionary.org/wiki/melħ) means salt. 

## License

© 2026 Code Hive Tx, LLC

[Apache-2.0](./LICENSE)