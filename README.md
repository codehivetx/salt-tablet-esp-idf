# Salt Tablet (ESP-IDF)

[![ESP-IDF CI](https://github.com/codehivetx/salt-tablet-esp-idf/actions/workflows/esp-idf.yml/badge.svg)](https://github.com/codehivetx/salt-tablet-esp-idf/actions/workflows/esp-idf.yml)
[![melh protocol](https://github.com/codehivetx/salt-tablet-esp-idf/actions/workflows/melh.yml/badge.svg)](https://github.com/codehivetx/salt-tablet-esp-idf/actions/workflows/melh.yml)

This is a Salt Tablet.

It will be a hardware device that becomes a TTY, over RS485 link. 

See [codehivetx/ernst](https://github.com/codehivetx/ernst) for a terminal server on the back end that can talk to this.


See [melħ-protocol](./melh-protocol/README.md) for the protocol used on top of modbus.

Work in progress.

- made for [ESP-IDF](https://docs.waveshare.com/ESP32-ESP-IDF-Tutorials) v5.x

## Linting

This project uses **clang-format** and **clang-tidy** for C++ style/format and static analysis.

Run the provided `lint.sh` script:

```sh
# Dry-run format check (no modifications)
./lint.sh check

# Fix formatting violations automatically
./lint.sh fix

# Run clang-tidy static analysis
./lint.sh tidy

# Quiet mode (exit non-zero on errors)
./lint.sh tidy-check
```

For detailed configuration, see [LINTING.md](./LINTING.md).

## Author

Steven R. Loomis <https://srl295.github.io>

## Device

- See: <https://github.com/waveshareteam/ESP32-S3-Touch-LCD-7.git>

## License

Apache-2.0, see [LICENSE](./LICENSE)

Portions by Waveshare (same license)
originally from <https://github.com/waveshareteam/ESP32-S3-Touch-LCD-7.git>

Other portions by Lup Yuen Lee, from <https://github.com/lupyuen/lvglterm> 

Source Code Pro is [OFL 1.1](./main/fonts/OFL.txt)
