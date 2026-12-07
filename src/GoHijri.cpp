#include "GoHijri.h"
#include "UmmAlQuraData.h"

#if defined(__AVR__)
#include <avr/pgmspace.h>
#define GOHIJRI_PGM_READ_WORD(p) pgm_read_word(p)
#elif defined(ESP8266)
#include <pgmspace.h>
#define GOHIJRI_PGM_READ_WORD(p) pgm_read_word(p)
#else
#define GOHIJRI_PGM_READ_WORD(p) (*(p))
#endif

namespace gohijri {
namespace {

// JDN offset for the arithmetic calendar. 1 Muharram 1 H is JDN 1948440,
// so the integer day count is jdn - kHijriJdnOffset.
const int32_t kHijriJdnOffset = 1948439;

// Umm al-Qura uses Modified Chronological Julian Day Number.
const int32_t kUmmAlQuraEpochJdn = 2400000;

bool isLeapGregorianYear(int32_t year) {
  return (year % 4 == 0) && (year % 100 != 0 || year % 400 == 0);
}

bool isLeapJulianYear(int32_t year) {
  return year % 4 == 0;
}

uint8_t daysInGregorianMonth(int32_t year, uint8_t month) {
  static const uint8_t days[] = {
      31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

  if (month == 2) {
    // The source library follows the historical Julian calendar before the
    // Gregorian cutover. February 1582 is therefore a Julian month.
    const bool leap = (year > 1582) ? isLeapGregorianYear(year)
                                    : isLeapJulianYear(year);
    return leap ? 29 : 28;
  }

  return days[month - 1];
}

bool isLeapYear(int32_t year, LeapYearsPattern pattern) {
  const int32_t y = year % 30;

  switch (pattern) {
    case LEAP_YEARS_DEFAULT:
      switch (y) {
        case 2:
        case 5:
        case 7:
        case 10:
        case 13:
        case 16:
        case 18:
        case 21:
        case 24:
        case 26:
        case 29:
          return true;
        default:
          return false;
      }

    case LEAP_YEARS_BASE15:
      switch (y) {
        case 2:
        case 5:
        case 7:
        case 10:
        case 13:
        case 15:
        case 18:
        case 21:
        case 24:
        case 26:
        case 29:
          return true;
        default:
          return false;
      }

    case LEAP_YEARS_FATTIMID:
      switch (y) {
        case 2:
        case 5:
        case 8:
        case 10:
        case 13:
        case 16:
        case 19:
        case 21:
        case 24:
        case 27:
        case 29:
          return true;
        default:
          return false;
      }

    case LEAP_YEARS_HABASH_AL_HASIB:
      // The documented pattern includes year 30 of the 30-year cycle.
      // After modulo 30 that year is 0, so 0 is used here.
      switch (y) {
        case 0:
        case 2:
        case 5:
        case 8:
        case 11:
        case 13:
        case 16:
        case 19:
        case 21:
        case 24:
        case 27:
          return true;
        default:
          return false;
      }
  }

  return false;
}

uint8_t daysInHijriMonth(int32_t year, uint8_t month,
                         LeapYearsPattern pattern) {
  uint8_t days = (uint8_t)(29 + (month % 2));
  if (month == 12 && isLeapYear(year, pattern)) {
    days = 30;
  }
  return days;
}

int32_t gregorianToJdn(const GregorianDate& date) {
  const int32_t a = (14 - date.month) / 12;
  const int32_t y = date.year + 4800 - a;
  const int32_t m = date.month + 12 * a - 3;

  const bool isGregorian =
      (date.year > 1582) ||
      (date.year == 1582 &&
       (date.month > 10 || (date.month == 10 && date.day >= 15)));

  if (isGregorian) {
    return date.day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 +
           y / 400 - 32045;
  }

  return date.day + (153 * m + 2) / 5 + 365 * y + y / 4 - 32083;
}

GregorianDate jdnToGregorian(int32_t jdn) {
  int32_t b = 0;
  int32_t c = 0;

  if (jdn >= 2299161) {
    const int32_t a = jdn + 32044;
    b = (4 * a + 3) / 146097;
    c = a - (146097 * b) / 4;
  } else {
    c = jdn + 32082;
  }

  const int32_t d = (4 * c + 3) / 1461;
  const int32_t e = c - (1461 * d) / 4;
  const int32_t m = (5 * e + 2) / 153;

  GregorianDate result;
  result.day = (uint8_t)(e - (153 * m + 2) / 5 + 1);
  result.month = (uint8_t)(m + 3 - 12 * (m / 10));
  result.year = (jdn >= 2299161) ? (100 * b + d - 4800 + m / 10)
                                 : (d - 4800 + m / 10);
  return result;
}

int32_t ummAlQuraLunationAt(size_t index) {
  return detail::kUmmAlQuraLunationBase + (int32_t)GOHIJRI_PGM_READ_WORD(
      &detail::kUmmAlQuraLunationOffsets[index]);
}

bool isBeforeDate(const GregorianDate& date, int32_t year, uint8_t month,
                  uint8_t day) {
  if (date.year != year) {
    return date.year < year;
  }
  if (date.month != month) {
    return date.month < month;
  }
  return date.day < day;
}

bool isAfterDate(const GregorianDate& date, int32_t year, uint8_t month,
                 uint8_t day) {
  if (date.year != year) {
    return date.year > year;
  }
  if (date.month != month) {
    return date.month > month;
  }
  return date.day > day;
}

}  // namespace

bool isGregorianDateValid(const GregorianDate& date) {
  if (date.year < -4712 || date.month < 1 || date.month > 12 || date.day < 1) {
    return false;
  }

  // The Gregorian reform skipped these ten dates.
  if (date.year == 1582 && date.month == 10 && date.day >= 5 &&
      date.day <= 14) {
    return false;
  }

  return date.day <= daysInGregorianMonth(date.year, date.month);
}

bool isHijriDateValid(const HijriDate& date) {
  if (date.pattern > LEAP_YEARS_HABASH_AL_HASIB || date.year < 1 ||
      date.month < 1 || date.month > 12 || date.day < 1) {
    return false;
  }

  return date.day <= daysInHijriMonth(date.year, date.month, date.pattern);
}

bool isUmmAlQuraDateValid(const UmmAlQuraDate& date) {
  if (date.year < 1356 || date.year > 1500 || date.month < 1 ||
      date.month > 12 || date.day < 1 || date.day > 30) {
    return false;
  }

  const int32_t lunationIdx =
      date.month + 12 * (date.year - 1) - 16260;
  if (lunationIdx < 1 ||
      (size_t)lunationIdx >= detail::kUmmAlQuraLunationCount) {
    return false;
  }

  const int32_t start = ummAlQuraLunationAt((size_t)lunationIdx - 1);
  const int32_t end = ummAlQuraLunationAt((size_t)lunationIdx);
  return date.day <= (end - start);
}

Status createHijriDate(const GregorianDate& date, HijriDate& result,
                       LeapYearsPattern pattern) {
  result = HijriDate();

  if (pattern > LEAP_YEARS_HABASH_AL_HASIB ||
      !isGregorianDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const int32_t jdn = gregorianToJdn(date);
  int32_t islamicDays = jdn - kHijriJdnOffset;
  if (islamicDays <= 0) {
    // 1 Muharram 1 H is the first valid day. The Go source allowed the
    // previous day through as year 0, which is not a valid Hijri date.
    return STATUS_BEFORE_HIJRI;
  }

  const int32_t nCycles = islamicDays / 10631;
  int32_t leftoverDays = islamicDays % 10631;
  const int32_t leftoverYears = leftoverDays / 354;
  leftoverDays %= 354;

  for (int32_t year = 1; year <= leftoverYears; ++year) {
    if (isLeapYear(year, pattern)) {
      --leftoverDays;
    }
  }

  int32_t hijriYear = nCycles * 30 + leftoverYears;
  if (leftoverDays > 0) {
    ++hijriYear;
  } else {
    leftoverDays += 354;
    if (isLeapYear(hijriYear, pattern)) {
      ++leftoverDays;
    }
  }

  int32_t hijriDay = 0;
  int32_t hijriMonth = 0;
  const bool inLeapYear = isLeapYear(hijriYear, pattern);

  for (int32_t month = 1; month <= 12; ++month) {
    hijriMonth = month;
    int32_t daysInMonth = 29 + (month % 2);
    if (inLeapYear && month == 12) {
      daysInMonth = 30;
    }

    leftoverDays -= daysInMonth;
    if (leftoverDays <= 0) {
      hijriDay = leftoverDays + daysInMonth;
      break;
    }
  }

  result.year = hijriYear;
  result.month = (uint8_t)hijriMonth;
  result.day = (uint8_t)hijriDay;
  result.pattern = pattern;
  return STATUS_OK;
}

Status createUmmAlQuraDate(const GregorianDate& date,
                           UmmAlQuraDate& result) {
  result = UmmAlQuraDate();

  if (!isGregorianDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const GregorianDate first = {1937, 3, 14};
  const GregorianDate last = {2077, 11, 16};
  if (isBeforeDate(date, first.year, first.month, first.day) ||
      isAfterDate(date, last.year, last.month, last.day)) {
    return STATUS_OUTSIDE_UMM_AL_QURA;
  }

  const int32_t jdn = gregorianToJdn(date);
  const int32_t mcjdn = jdn - kUmmAlQuraEpochJdn;

  int lunationIdx = -1;
  for (size_t i = 0; i < detail::kUmmAlQuraLunationCount; ++i) {
    if (ummAlQuraLunationAt(i) > mcjdn) {
      lunationIdx = (int)i;
      break;
    }
  }

  if (lunationIdx < 1 ||
      (size_t)lunationIdx >= detail::kUmmAlQuraLunationCount) {
    return STATUS_OUT_OF_RANGE;
  }

  const int32_t iln = lunationIdx + 16260;
  const int32_t ii = (iln - 1) / 12;
  const int32_t year = ii + 1;
  const uint8_t month = (uint8_t)(iln - 12 * ii);
  const int32_t start = ummAlQuraLunationAt((size_t)lunationIdx - 1);
  const int32_t day = mcjdn - start + 1;

  result.year = year;
  result.month = month;
  result.day = (uint8_t)day;
  // The Go source produced a 1-based weekday. This port uses the usual
  // 0 = Sunday convention, matching struct tm::tm_wday.
  result.weekday = (uint8_t)((jdn + 1) % 7);
  return STATUS_OK;
}

Status hijriToGregorian(const HijriDate& date, GregorianDate& result) {
  result = GregorianDate();

  if (!isHijriDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const int32_t passedYear = date.year - 1;
  const int32_t nCycles = passedYear / 30;
  const int32_t leftoverYears = passedYear % 30;
  int32_t passedDays = nCycles * 10631 + leftoverYears * 354;

  for (int32_t year = 1; year <= leftoverYears; ++year) {
    if (isLeapYear(year, date.pattern)) {
      ++passedDays;
    }
  }

  const int32_t passedMonths = date.month - 1;
  for (int32_t month = 1; month <= passedMonths; ++month) {
    passedDays += 29 + (month % 2);
  }

  passedDays += date.day;

  const int32_t jdn = kHijriJdnOffset + passedDays;
  result = jdnToGregorian(jdn);
  return STATUS_OK;
}

Status ummAlQuraToGregorian(const UmmAlQuraDate& date,
                            GregorianDate& result) {
  result = GregorianDate();

  if (!isUmmAlQuraDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const int32_t lunationIdx =
      date.month + 12 * (date.year - 1) - 16260;
  const int32_t start = ummAlQuraLunationAt((size_t)lunationIdx - 1);
  const int32_t mcjdn = date.day - 1 + start;
  const int32_t jdn = mcjdn + kUmmAlQuraEpochJdn;

  result = jdnToGregorian(jdn);
  return STATUS_OK;
}

const char* hijriMonthName(uint8_t month) {
  static const char* const names[] = {
      "",
      "Muharram",
      "Safar",
      "Rabiul Awal",
      "Rabiul Akhir",
      "Jumadil Awal",
      "Jumadil Akhir",
      "Rajab",
      "Syaban",
      "Ramadan",
      "Syawal",
      "Zulkaidah",
      "Zulhijah",
  };

  if (month < 1 || month > 12) {
    return "";
  }
  return names[month];
}

const char* weekdayName(uint8_t weekday) {
  static const char* const names[] = {
      "Sunday",
      "Monday",
      "Tuesday",
      "Wednesday",
      "Thursday",
      "Friday",
      "Saturday",
  };

  if (weekday > 6) {
    return "";
  }
  return names[weekday];
}

}  // namespace gohijri
