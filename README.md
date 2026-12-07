# GoHijri

[![MIT License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Arduino Lint](https://github.com/Andrisetianabrata/go-hijri-arduino/actions/workflows/lint.yml/badge.svg)](https://github.com/Andrisetianabrata/go-hijri-arduino/actions/workflows/lint.yml)
[![Compile examples](https://github.com/Andrisetianabrata/go-hijri-arduino/actions/workflows/compile.yml/badge.svg)](https://github.com/Andrisetianabrata/go-hijri-arduino/actions/workflows/compile.yml)

Gregorian, arithmetic Hijri, and Umm al-Qura date conversion for Arduino, ESP32,
and ESP8266.

GoHijri is a C++ port of the Go package [**go-hijri**](https://github.com/hablullah/go-hijri)
by Radhi Fadlillah. Same calendars, same conversions, but with plain integer
Julian Day Number arithmetic instead of Go's `time` and `juliandays` packages, so
it needs no clock and no standard library time support.

> **Original project:** <https://github.com/hablullah/go-hijri> (Go, MIT).
> The conversion logic, the Umm al-Qura table, and the test data all come from
> there. This repository only adds the C++ implementation and the Arduino
> packaging.

## Features

- Two calendars: arithmetic Hijri (four 30-year leap-year patterns) and Umm al-Qura.
- Both directions: Gregorian to Hijri and Hijri to Gregorian.
- No dynamic allocation, no global mutable state, no external dependencies.
- No `Arduino.h`, no `time.h`, no RTC requirement: pass the date fields yourself.
- Umm al-Qura table stored as `uint16_t` offsets in `PROGMEM` on AVR and ESP8266,
  read directly on ESP32 and other memory-mapped targets.
- Works as a plain C++11 library outside Arduino too.

## Supported calendars

| Calendar | Range | How it is computed |
| --- | --- | --- |
| Arithmetic Hijri | 1 Muharram 1 H (16 July 622) onward | 30-year cycle of 10 631 days |
| Umm al-Qura | 14 March 1937 – 16 November 2077 | Table of 1741 lunation start days |

Leap-year patterns for the arithmetic calendar:

| Constant | Leap years in the 30-year cycle |
| --- | --- |
| `LEAP_YEARS_DEFAULT` | 2, 5, 7, 10, 13, 16, 18, 21, 24, 26, 29 |
| `LEAP_YEARS_BASE15` | 2, 5, 7, 10, 13, 15, 18, 21, 24, 26, 29 (Microsoft "Kuwaiti algorithm") |
| `LEAP_YEARS_FATTIMID` | 2, 5, 8, 10, 13, 16, 19, 21, 24, 27, 29 (Fatimid empire) |
| `LEAP_YEARS_HABASH_AL_HASIB` | 2, 5, 8, 11, 13, 16, 19, 21, 24, 27, 30 (Habash al-Hasib) |

## Install

### Arduino Library Manager

GoHijri is registered with the Arduino Library Manager. Install it from
**Sketch → Include Library → Manage Libraries…** by searching for `GoHijri`.
If it does not show up yet, the indexer has not picked up the latest release;
that usually takes under an hour and never more than a day.

### Manual install

Download the latest release and extract it into your sketchbook `libraries`
folder, so that you end up with `libraries/go-hijri-arduino/`, or clone it
directly:

```sh
cd <sketchbook>/libraries
git clone https://github.com/Andrisetianabrata/go-hijri-arduino.git
```

Restart the IDE afterwards.

### PlatformIO

From the [PlatformIO Registry](https://registry.platformio.org/libraries/bratas/GoHijri):

```ini
lib_deps = bratas/GoHijri@^1.0.1
```

Or straight from this repository, which works without the registry:

```ini
lib_deps = https://github.com/Andrisetianabrata/go-hijri-arduino.git
```

## Quick start

```cpp
#include <GoHijri.h>

using namespace gohijri;

void setup() {
  Serial.begin(115200);

  // Replace with a date from an RTC, a GPS, or the system clock.
  GregorianDate today = {2026, 12, 7};

  char line[48];

  HijriDate hijri;
  if (createHijriDate(today, hijri) == STATUS_OK) {
    snprintf(line, sizeof(line), "%04ld-%02u-%02u H",
             (long)hijri.year, hijri.month, hijri.day);
    Serial.println(line);  // 1448-06-26 H
  }

  UmmAlQuraDate ummAlQura;
  if (createUmmAlQuraDate(today, ummAlQura) == STATUS_OK) {
    snprintf(line, sizeof(line), "%s, %u %s %d H",
             weekdayName(ummAlQura.weekday), ummAlQura.day,
             hijriMonthName(ummAlQura.month), ummAlQura.year);
    Serial.println(line);  // Monday, 27 Jumadil Akhir 1448 H
  }
}

void loop() {}
```

The full example is in [`examples/ConvertDate`](examples/ConvertDate/ConvertDate.ino).
It also shows the reverse conversion and a Hijri to Gregorian round trip.

The two calendars can differ by a day. Umm al-Qura follows the announced Saudi
calendar, while the arithmetic calendar is a fixed cycle, so pick one and stay
with it for display.

## Reading the date from the board clock

The library only converts numbers, so the time zone and the source of "today"
are your responsibility.

**ESP32 / ESP8266**, using the system clock and the POSIX time zone string for
UTC+7 (`WIB-7`, the sign is inverted compared with the usual offset):

```cpp
#include <time.h>

configTzTime("WIB-7", "pool.ntp.org");

time_t now = time(nullptr);
struct tm local = *localtime(&now);

GregorianDate today = {
    local.tm_year + 1900,
    (uint8_t)(local.tm_mon + 1),
    (uint8_t)local.tm_mday,
};
```

Use `localtime`, not `gmtime`, so the date matches the user's calendar day. For a
DS3231 or another RTC, read the registers and fill `GregorianDate` directly.

## API

All functions live in the `gohijri` namespace and return a `Status`.

```cpp
bool isGregorianDateValid(const GregorianDate& date);
bool isHijriDateValid(const HijriDate& date);
bool isUmmAlQuraDateValid(const UmmAlQuraDate& date);

Status createHijriDate(const GregorianDate& date, HijriDate& result,
                       LeapYearsPattern pattern = LEAP_YEARS_DEFAULT);
Status createUmmAlQuraDate(const GregorianDate& date, UmmAlQuraDate& result);

Status hijriToGregorian(const HijriDate& date, GregorianDate& result);
Status ummAlQuraToGregorian(const UmmAlQuraDate& date, GregorianDate& result);

const char* hijriMonthName(uint8_t month);
const char* weekdayName(uint8_t weekday);
```

| Status | Meaning |
| --- | --- |
| `STATUS_OK` | Conversion succeeded |
| `STATUS_INVALID_DATE` | A field is out of range, or the date is one of the ten skipped Gregorian reform days (5–14 October 1582) |
| `STATUS_BEFORE_HIJRI` | The Gregorian date is earlier than 1 Muharram 1 H |
| `STATUS_OUTSIDE_UMM_AL_QURA` | The Gregorian date is outside 14 March 1937 – 16 November 2077 |
| `STATUS_OUT_OF_RANGE` | Internal guard for a table lookup outside the covered lunations; not reachable with valid input inside the supported range |

### Types

```cpp
struct GregorianDate { int32_t year; uint8_t month; uint8_t day; };
struct HijriDate     { int32_t year; uint8_t month; uint8_t day; LeapYearsPattern pattern; };
struct UmmAlQuraDate { int32_t year; uint8_t month; uint8_t day; uint8_t weekday; };
```

`weekday` uses the `struct tm` convention: 0 = Sunday through 6 = Saturday, so
`WEEKDAY_SUNDAY` … `WEEKDAY_SATURDAY` can be compared directly with
`tm_wday`.

`hijriMonthName()` returns English names (`Muharram`, `Safar`, … `Zulhijah`) and
an empty string for an invalid month. `weekdayName()` does the same for the
weekday. Both return pointers to constant strings in flash on AVR, so do not
free them.

## Behaviour

- Gregorian dates before 15 October 1582 are interpreted with the Julian
  calendar, matching the Go source and the historical cutover. The ten days
  skipped by the Gregorian reform are rejected.
- `HijriDate::pattern` is part of the date for the arithmetic calendar: the same
  day can map to a different Gregorian date under a different leap pattern.
- The Umm al-Qura range is fixed and checked before the table is read.

## Memory and code size

- The Umm al-Qura table is 1741 entries of `uint16_t` offsets from `28607`:
  3482 bytes of flash, about 3.4 KB.
- On AVR and ESP8266 the table lives in flash and is read with `pgm_read_word`.
  On ESP32 and other memory-mapped targets it is read directly, with no `memcpy`
  into RAM.
- No heap use at all. The only mutable state is what you pass in.
- On x86-64 with `-Os`, the whole translation unit is about 5.9 KB of `.text`.
  AVR and ESP32 builds will differ; the table dominates.

The header-only `UmmAlQuraData.h` is generated, so treat it as a build artifact
and do not edit it by hand.

## Differences from the Go package

The conversions match the Go implementation for 51 383 consecutive dates
(1937-03-14 through 2077-11-16). Three bugs were fixed while porting:

1. **Weekday.** The Go code built a 1-based weekday and cast it straight to
   `time.Weekday`, which shifted every weekday by one day. GoHijri returns
   0 = Sunday, matching `struct tm`.
2. **Day before the epoch.** The Go code returned Hijri year 0 for
   15 July 622, the day before 1 Muharram 1 H. GoHijri rejects it with
   `STATUS_BEFORE_HIJRI`.
3. **Habash al-Hasib year 30.** The documented pattern marks year 30 of the
   30-year cycle as leap, but `year % 30` turns it into 0, so the Go `case 30`
   was unreachable. GoHijri treats 0 as the leap year.

## Verification

The repository ships the CSV data sets from the Go project
(`test/hijri.csv`, `test/ummalqura.csv`, 22 280 rows each) and a native C++
harness that checks them plus exhaustive round trips:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic \
  -I src src/GoHijri.cpp test/native/test.cpp -o gohijri_test
./gohijri_test
```

Expected output:

```
Hijri CSV: 22280 rows
Umm al-Qura CSV: 22280 rows
7136272 checks, 0 failures
```

Run it from the repository root, because the harness opens `test/*.csv`
relative to the working directory.

A separate comparison against the Go implementation over 51 383 dates reported
0 mismatches for both calendars, including weekdays.

### Static checks

```sh
arduino-lint --compliance strict --recursive .
```

GitHub Actions runs `arduino-lint` and compiles the example for
`arduino:avr:uno`, `esp32:esp32`, and `esp8266:esp8266` on every push.

## Regenerating the Umm al-Qura table

`src/UmmAlQuraData.h` is generated from the upstream Go source. The generator
reads `ummalqura.go` from a sibling checkout of `go-hijri` when it exists,
otherwise it downloads the pinned upstream source:

```sh
python tools/generate_umm_al_qura_table.py
```

Use `--source` to point at a specific `ummalqura.go` and `--output` to change
the destination.

## Releasing

The Library Manager indexer picks up annotated tags, so a release is:

1. Bump `version` in `library.properties` and `library.json`.
2. Update `CHANGELOG.md`.
3. Commit, then `git tag 1.0.0 && git push origin main --tags`.
4. Optionally create a GitHub release from that tag.

## Credits

- [Radhi Fadlillah](https://github.com/hablullah) for
  [go-hijri](https://github.com/hablullah/go-hijri), the original Go
  implementation, its Umm al-Qura table, and its test data.
- The Umm al-Qura dates follow the Saudi announced calendar; the arithmetic
  calendar follows the 30-year cycle rules described above.

## License

MIT. See [LICENSE](LICENSE).
