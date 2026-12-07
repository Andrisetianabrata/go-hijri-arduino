// GoHijri: Gregorian, arithmetic Hijri, and Umm al-Qura date conversion.
// C++ port of https://github.com/hablullah/go-hijri.
//
// The API uses plain integer date structs, so it works on Arduino, ESP32,
// and native C++ without <time.h> or a real-time clock. Following the Go
// source, dates before 15 October 1582 use the Julian calendar.

#ifndef GO_HIJRI_H
#define GO_HIJRI_H

#include <stdint.h>
#include <stddef.h>

namespace gohijri {

// Same order as the Go LeapYearsPattern values.
enum LeapYearsPattern : uint8_t {
  LEAP_YEARS_DEFAULT = 0,
  LEAP_YEARS_BASE15 = 1,
  LEAP_YEARS_FATTIMID = 2,
  LEAP_YEARS_HABASH_AL_HASIB = 3
};

enum Status : uint8_t {
  STATUS_OK = 0,
  STATUS_INVALID_DATE,
  STATUS_BEFORE_HIJRI,
  STATUS_OUTSIDE_UMM_AL_QURA,
  STATUS_OUT_OF_RANGE
};

// 0 = Sunday, 1 = Monday, ... 6 = Saturday. This matches struct tm::tm_wday.
enum Weekday : uint8_t {
  WEEKDAY_SUNDAY = 0,
  WEEKDAY_MONDAY = 1,
  WEEKDAY_TUESDAY = 2,
  WEEKDAY_WEDNESDAY = 3,
  WEEKDAY_THURSDAY = 4,
  WEEKDAY_FRIDAY = 5,
  WEEKDAY_SATURDAY = 6
};

struct GregorianDate {
  int32_t year;
  uint8_t month;
  uint8_t day;
};

struct HijriDate {
  int32_t year;
  uint8_t month;
  uint8_t day;
  LeapYearsPattern pattern;
};

struct UmmAlQuraDate {
  int32_t year;
  uint8_t month;
  uint8_t day;
  uint8_t weekday;  // See Weekday.
};

// Date validation. Blank Gregorian days 5..14 October 1582 are rejected.
bool isGregorianDateValid(const GregorianDate& date);
bool isHijriDateValid(const HijriDate& date);
bool isUmmAlQuraDateValid(const UmmAlQuraDate& date);

// Gregorian to Hijri. The arithmetic calendar supports dates on or after
// 16 July 622 (1 Muharram 1 H). The Umm al-Qura calendar supports
// 14 March 1937 through 16 November 2077.
Status createHijriDate(const GregorianDate& date, HijriDate& result,
                       LeapYearsPattern pattern = LEAP_YEARS_DEFAULT);
Status createUmmAlQuraDate(const GregorianDate& date, UmmAlQuraDate& result);

// Hijri to Gregorian.
Status hijriToGregorian(const HijriDate& date, GregorianDate& result);
Status ummAlQuraToGregorian(const UmmAlQuraDate& date, GregorianDate& result);

// Names for display. Return an empty string for an invalid index.
const char* hijriMonthName(uint8_t month);
const char* weekdayName(uint8_t weekday);

}  // namespace gohijri

#endif  // GO_HIJRI_H
