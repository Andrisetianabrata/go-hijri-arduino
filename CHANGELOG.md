# Changelog

All notable changes to this library are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/).

## [1.0.1] - 2026-12-07

Packaging only, no code change.

### Changed

- `library.json` puts Andrisetianabrata first in `authors`. The PlatformIO
  Registry shows "by" from the first entry, so 1.0.0 was credited to Radhi
  Fadlillah even though he wrote the original Go package. He stays second and
  the README, `LICENSE`, and `library.properties` still credit him.
- Added `headers` to `library.json` so the registry lists `GoHijri.h`.
- README documents the PlatformIO Registry install and drops the "once the
  registry entry is merged" wording.

## [1.0.0] - 2026-12-07

First public release of the C++ / Arduino port.

### Added

- Gregorian to arithmetic Hijri conversion with the four 30-year leap-year
  patterns of the Go package (`LEAP_YEARS_DEFAULT`, `LEAP_YEARS_BASE15`,
  `LEAP_YEARS_FATTIMID`, `LEAP_YEARS_HABASH_AL_HASIB`).
- Gregorian to Umm al-Qura conversion for 14 March 1937 through
  16 November 2077, plus the reverse conversions.
- Date validation, status codes, Hijri month names, and weekday names.
- Umm al-Qura lunation table generated from the upstream Go source, stored as
  `uint16_t` offsets (about 3.5 KB) in `PROGMEM` on AVR and ESP8266.
- Example sketch `examples/ConvertDate`.
- Native test harness with the CSV data sets from the Go repository.

### Fixed

Compared with the Go implementation:

- `weekday` is returned with the `struct tm` convention (0 = Sunday) instead of
  a 1-based value cast to the weekday type, which shifted every weekday by one
  day.
- The date one day before 1 Muharram 1 H is rejected instead of being returned
  as Hijri year 0.
- Year 30 of the `LEAP_YEARS_HABASH_AL_HASIB` cycle is treated as leap. In the
  Go code the `case 30` was unreachable after `year % 30`.
