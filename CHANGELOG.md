# Changelog

## [v1.5.9](https://github.com/andrewjswan/duco-miner/commits/v1.5.5/compare/v1.5.7...v1.5.9) - 2026-12-14

### What's Changed

[![Downloads](https://img.shields.io/github/downloads/andrewjswan/duco-miner/v1.6.0/total)](https://github.com/andrewjswan/duco-miner/releases/tag/v1.6.0)

### 💎 Duino-Coin (DUCO) Miner

- Bump version to `1.5.9` @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/30)

### 🧩 DUCO Component

- Add jitter to Poolpicker requests @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/31)
- Bump version to `2026.12.5` @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/29)
- Include target host and port in connection failure log messages @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/28)
- Reduce node connection watchdog timeout from 100s to 50s to prevent race condition with poolpicker @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/27)
- Add SO_RCVTIMEO and SO_SNDTIMEO socket timeouts to prevent blocking hangs in mining_esp32.cpp @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/26)

### 🤝 Support

If you like the project, you can support it with a star ⭐ on GitHub.

### 📝 Changelog

**Full Changelog**: https://github.com/andrewjswan/duco-miner/compare/v1.5.7...v1.5.9

## [v1.5.7](https://github.com/andrewjswan/duco-miner/commits/v1.5.5/compare/v1.5.5...v1.5.7) - 2026-12-09

### What's Changed

[![Downloads](https://img.shields.io/github/downloads/andrewjswan/duco-miner/v1.5.7/total)](https://github.com/andrewjswan/duco-miner/releases/tag/v1.5.7)

### 🚀 Features

- Migrate ESP32 poolpicker to HTTPS via esp_http_client and fix duplicate JOB payload bug @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/23)

### 💎 Duino-Coin (DUCO) Miner

- Bump version to `1.5.7` @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/24)

### 🧩 DUCO Component

- Migrate ESP32 poolpicker to HTTPS via esp_http_client and fix duplicate JOB payload bug @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/23)
- Bump version to `2026.12.1` @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/22)
- Fix -Wformat compiler warnings in mining_esp32.cpp @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/21)
- Fix compilation on ESPHome 2026.x by including alloc_helpers.h @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/20)
- Duco: Bump version to 2026.7.1 @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/15)
- Duco: Fixed an issue with the current pool sensor @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/14)

### 🐛 Bug Fixes

- Migrate ESP32 poolpicker to HTTPS via esp_http_client and fix duplicate JOB payload bug @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/23)
- Fix -Wformat compiler warnings in mining_esp32.cpp @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/21)
- Fix compilation on ESPHome 2026.x by including alloc_helpers.h @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/20)
- Duco: Fixed an issue with the current pool sensor @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/14)

### 🧰 Maintenance

- DEP: Bump github/issue-labeler from 3.4 to 3.5 @[dependabot\[bot\]](https://github.com/apps/dependabot) (https://github.com/andrewjswan/duco-miner/pull/19)
- DEP: Bump actions/setup-python from 6 to 7 @[dependabot\[bot\]](https://github.com/apps/dependabot) (https://github.com/andrewjswan/duco-miner/pull/18)
- Documentation: Add Title and Descriptions for Social cards @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/17)
- Documentation: Performance Impact on ESP8266 @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/16)
- Add Changelog workflow @andrewjswan (https://github.com/andrewjswan/duco-miner/pull/12)

### 🤝 Support

If you like the project, you can support it with a star ⭐ on GitHub.

### 📝 Changelog

**Full Changelog**: https://github.com/andrewjswan/duco-miner/compare/v1.5.5...v1.5.7

## [v1.5.5](https://github.com/andrewjswan/duco-miner/commits/v1.5.5) - 2026-06-15

* Initial Release

## What's Changed

* 2026.6.3: Duco Component - Initial Commit by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/2
* Templates / Millestone by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/3
* Add Documentation by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/1
* Add `Configuration` as `Package` by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/4
* Add `permissions` for labeler workflow by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/6
* Duco: Add `USE_DUCO_MINER` define by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/5
* Duco: Move string getters to .cpp by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/7
* Duco: split `esp32` and `esp8266` code by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/8
* Duco: split `esp32` and `esp8266` code by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/9
* Duco: Add `ESPHome` version to Duino `IoT` by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/10
* Duco: optimization by @andrewjswan in https://github.com/andrewjswan/duco-miner/pull/11

## New Contributors

* @andrewjswan made their first contribution in https://github.com/andrewjswan/duco-miner/pull/2

## 🤝 Support

If you like the project, you can support it with a star ⭐ on GitHub.

## 📝 Changelog

**Full Changelog**: https://github.com/andrewjswan/svitlobot/commits/v1.5.5
