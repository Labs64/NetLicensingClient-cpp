#ifndef __DATATYPES_H__
#define __DATATYPES_H__

#include <stdint.h>
#include <chrono>
#include <iterator>
#include <locale>
#include <list>
#include <sstream>
#include <string>

#include "netlicensing/exception.h"

#ifdef __GNUC__
#define DEPRECATED(decl) decl __attribute__ ((deprecated))
#elif defined(_MSC_VER)
#define DEPRECATED(decl) __declspec(deprecated) decl
#else
#pragma message("WARNING: DEPRECATED declaration for this compiler is not defined")
#define DEPRECATED(decl) decl
#endif

namespace netlicensing {
  // This is a simplified version of std::optional (or boost::optional) to avoid dependency
  // on not yet widely supported C++17 or external library (boost).
  template <typename T>
  class Optional {
    bool available_i;
    T value_i;

  public:
    Optional() : available_i(false), value_i() {}
    Optional(T value) : available_i(true), value_i(value) {}
    Optional(const char* value);

    bool operator()() const { return available_i; }

    operator T() const { return value_i; }

    std::string toString() const;
  };

  /**
   * A point in time as NetLicensing writes it (ISO 8601), for example "2026-01-31T12:00:00Z".
   * The text is kept as received; toTimePoint() parses it.
   */
  class Date {
    std::string value_i;

    // days since 1970-01-01 of a date in the Gregorian calendar, and back (H. Hinnant's algorithms)
    static int64_t daysFromCivil(int64_t year, unsigned month, unsigned day) {
      year -= month <= 2;
      const int64_t era = (year >= 0 ? year : year - 399) / 400;
      const unsigned yoe = static_cast<unsigned>(year - era * 400);
      const unsigned doy = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
      const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
      return era * 146097 + static_cast<int64_t>(doe) - 719468;
    }

    static void civilFromDays(int64_t z, int64_t& year, unsigned& month, unsigned& day) {
      z += 719468;
      const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
      const unsigned doe = static_cast<unsigned>(z - era * 146097);
      const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
      const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
      const unsigned mp = (5 * doy + 2) / 153;
      day = doy - (153 * mp + 2) / 5 + 1;
      month = mp < 10 ? mp + 3 : mp - 9;
      year = static_cast<int64_t>(yoe) + era * 400 + (month <= 2);
    }

    // reads exactly count digits at pos
    int number(size_t& pos, size_t count) const {
      int result = 0;
      for (size_t i = 0; i < count; ++i, ++pos) {
        if (pos >= value_i.size() || value_i[pos] < '0' || value_i[pos] > '9') fail();
        result = result * 10 + (value_i[pos] - '0');
      }
      return result;
    }

    void expect(size_t& pos, char c) const {
      if (pos >= value_i.size() || value_i[pos] != c) fail();
      ++pos;
    }

    void fail() const {
      throw MalformedArgumentsException("Not an ISO 8601 date: '" + value_i + "'");
    }

  public:
    Date(const std::string& value) : value_i(value) {}
    Date() {}

    /** The time in UTC, with millisecond precision. */
    Date(std::chrono::system_clock::time_point time) {
      const int64_t total = std::chrono::duration_cast<std::chrono::milliseconds>(time.time_since_epoch()).count();
      const int64_t perDay = 86400000;
      int64_t days = total / perDay;
      int64_t rest = total % perDay;
      if (rest < 0) {
        rest += perDay;
        --days;
      }
      int64_t year;
      unsigned month, day;
      civilFromDays(days, year, month, day);
      std::ostringstream out;
      out.imbue(std::locale::classic());  // no thousands separators in the year
      out.fill('0');
      auto two = [&out](int64_t v, int width) { out.width(width); out << v; };
      two(year, 4);
      out << '-';
      two(month, 2);
      out << '-';
      two(day, 2);
      out << 'T';
      two(rest / 3600000, 2);
      out << ':';
      two(rest / 60000 % 60, 2);
      out << ':';
      two(rest / 1000 % 60, 2);
      out << '.';
      two(rest % 1000, 3);
      out << 'Z';
      value_i = out.str();
    }

    bool isSet() const { return !value_i.empty(); }

    std::string toString() const { return value_i; }

    /**
     * Parses "YYYY-MM-DDThh:mm:ss", an optional fraction, and "Z" or "+hh:mm" / "-hh:mm".
     * Throws MalformedArgumentsException when the date is empty, written otherwise, or outside the range of
     * std::chrono::system_clock (about 1678 to 2262 where it counts nanoseconds).
     */
    std::chrono::system_clock::time_point toTimePoint() const {
      size_t pos = 0;
      const int year = number(pos, 4);
      expect(pos, '-');
      const int month = number(pos, 2);
      expect(pos, '-');
      const int day = number(pos, 2);
      expect(pos, 'T');
      const int hour = number(pos, 2);
      expect(pos, ':');
      const int minute = number(pos, 2);
      expect(pos, ':');
      const int second = number(pos, 2);
      int millis = 0;
      if (pos < value_i.size() && value_i[pos] == '.') {
        ++pos;
        const size_t start = pos;
        for (int scale = 100; pos < value_i.size() && value_i[pos] >= '0' && value_i[pos] <= '9'; ++pos, scale /= 10) {
          millis += (value_i[pos] - '0') * scale;
        }
        if (pos == start) fail();
      }
      int offset = 0;  // minutes east of UTC
      if (pos < value_i.size() && value_i[pos] == 'Z') {
        ++pos;
      } else {
        if (pos >= value_i.size() || (value_i[pos] != '+' && value_i[pos] != '-')) fail();
        const int sign = value_i[pos++] == '-' ? -1 : 1;
        const int offsetHours = number(pos, 2);
        expect(pos, ':');
        offset = sign * (offsetHours * 60 + number(pos, 2));
      }
      if (pos != value_i.size() || month < 1 || month > 12 || day < 1 || hour > 23 || minute > 59 || second > 59) fail();

      const int64_t days = daysFromCivil(year, month, day);
      int64_t checkYear;
      unsigned checkMonth, checkDay;
      civilFromDays(days, checkYear, checkMonth, checkDay);
      if (checkDay != static_cast<unsigned>(day)) fail();  // for example February 30

      const int64_t seconds = days * 86400 + hour * 3600 + minute * 60 + second - offset * 60;
      using std::chrono::duration_cast;
      using std::chrono::milliseconds;
      const int64_t total = seconds * 1000 + millis;
      if (total > duration_cast<milliseconds>((std::chrono::system_clock::duration::max)()).count() ||
          total < duration_cast<milliseconds>((std::chrono::system_clock::duration::min)()).count()) {
        throw MalformedArgumentsException("Date out of the range of system_clock: '" + value_i + "'");
      }
      return std::chrono::system_clock::time_point(
          std::chrono::duration_cast<std::chrono::system_clock::duration>(
              std::chrono::milliseconds(seconds * 1000 + millis)));
    }
  };

  /**
   * Decimal amount with two digits after the decimal point, for prices and totals.
   * Accepts "12", "12.5", "12.50" and "-3.25"; more than two decimal digits are rejected.
   */
  class FixedPoint {
    int64_t value_i;  // amount in hundredths

  public:
    FixedPoint(const std::string& value) : value_i(0) {
      const std::string expected = "Not supported formatting for fixed point value: '" + value +
          "', expected format: '123.45'";
      size_t pos = 0;
      bool negative = false;
      if (pos < value.size() && (value[pos] == '-' || value[pos] == '+')) {
        negative = (value[pos] == '-');
        ++pos;
      }
      int64_t whole = 0;
      size_t wholeDigits = 0;
      while (pos < value.size() && value[pos] >= '0' && value[pos] <= '9') {
        whole = whole * 10 + (value[pos] - '0');
        ++pos;
        ++wholeDigits;
      }
      int64_t fraction = 0;
      size_t fractionDigits = 0;
      if (pos < value.size() && value[pos] == '.') {
        ++pos;
        while (pos < value.size() && value[pos] >= '0' && value[pos] <= '9') {
          fraction = fraction * 10 + (value[pos] - '0');
          ++pos;
          ++fractionDigits;
        }
        if (fractionDigits == 0) throw MalformedArgumentsException(expected);
      }
      if (wholeDigits == 0 || fractionDigits > 2 || pos != value.size() || wholeDigits > 15) {
        throw MalformedArgumentsException(expected);
      }
      if (fractionDigits == 1) fraction *= 10;
      value_i = whole * 100 + fraction;
      if (negative) value_i = -value_i;
    }

    FixedPoint() : value_i(0) {}

    /** "0" for zero, otherwise the amount with two decimal digits, for example "12.50". */
    std::string toString() const {
      if (value_i == 0) return "0";
      int64_t absolute = value_i < 0 ? -value_i : value_i;
      std::ostringstream os;
      if (value_i < 0) os << '-';
      os << absolute / 100 << '.' << (absolute % 100 < 10 ? "0" : "") << absolute % 100;
      return os.str();
    }
  };


  typedef Optional<std::string> String_t;
  typedef Optional<FixedPoint> Decimal_t;
  typedef Optional<bool> Boolean_t;

  template<>
  inline Optional<std::string>::Optional(const char* value)
    : available_i(true), value_i(value) { }

  template<>
  inline std::string Optional<std::string>::toString() const {
    return value_i;
  }

  template<>
  inline std::string Optional<FixedPoint>::toString() const {
    return value_i.toString();
  }

  template<>
  inline Optional<bool>::Optional(const char* value)
    : available_i(true), value_i(std::string(value) == "true") { }

  template<>
  inline std::string Optional<bool>::toString() const {
    return value_i ? "true" : "false";
  }

  typedef std::list<std::pair<std::string, std::string> > parameters_type;

  enum class Currency {
    NONE,
    EUR,
    USD
  };
  inline const char* currencyToString(Currency v)
  {
    switch (v)
    {
      case Currency::NONE:  return "";
      case Currency::EUR:   return "EUR";
      case Currency::USD:   return "USD";
      default:    return "[Unknown Currency]";
    }
  }
  inline Currency stringToCurrency(const String_t& v)
  {
    if (std::string(v) == "") return Currency::NONE;
    else if (std::string(v) == "EUR") return Currency::EUR;
    else if (std::string(v) == "USD") return Currency::USD;
    else return Currency::NONE;
  }

  enum class TokenType {
    DEFAULT,
    APIKEY,
    SHOP,
    ACTION,
    /** A value this client does not know. It is never sent. */
    UNKNOWN
  };
  inline const char* tokenTypeToString(TokenType v)
  {
    switch (v)
    {
      case TokenType::DEFAULT:  return "DEFAULT";
      case TokenType::APIKEY:   return "APIKEY";
      case TokenType::SHOP:   return "SHOP";
      case TokenType::ACTION:   return "ACTION";
      case TokenType::UNKNOWN:  return "";
      default:    return "[Unknown TokenType]";
    }
  }
  inline TokenType stringToTokenType(const String_t& v)
  {
    if (std::string(v) == "DEFAULT") return TokenType::DEFAULT;
    else if (std::string(v) == "APIKEY") return TokenType::APIKEY;
    else if (std::string(v) == "SHOP") return TokenType::SHOP;
    else if (std::string(v) == "ACTION") return TokenType::ACTION;
    else return TokenType::UNKNOWN;
  }
  enum class TransactionStatus {
    /**
     * Transaction still running.
     */
    PENDING,
    /**
     * Transaction is closed.
     */
    CLOSED,
    /** A value this client does not know. It is never sent. */
    UNKNOWN
  };
  inline const char* transactionStatusToString(TransactionStatus v)
  {
    switch (v)
    {
      case TransactionStatus::PENDING:     return "PENDING";
      case TransactionStatus::CLOSED:      return "CLOSED";
      case TransactionStatus::UNKNOWN:     return "";
      default:          return "[Unknown TransactionStatus]";
    }
  }
  inline TransactionStatus stringToTransactionStatus(const String_t& v)
  {
    if (std::string(v) == "PENDING") return TransactionStatus::PENDING;
    else if (std::string(v) == "CLOSED") return TransactionStatus::CLOSED;
    else return TransactionStatus::UNKNOWN;
  }

  enum class TransactionSource {
    /**
     * Shop transaction.
     */
    SHOP,

    /**
     * Auto transaction for license create.
     */
    AUTO_LICENSE_CREATE,

    /**
     * Auto transaction for license update.
     */
    AUTO_LICENSE_UPDATE,

    /**
     * Auto transaction for license delete.
     */
    AUTO_LICENSE_DELETE,

    /**
     * Auto transaction for licensee create (with automatic licenses).
     */
    AUTO_LICENSEE_CREATE,

    /**
     * Auto transaction for licensee delete with forceCascade.
     */
    AUTO_LICENSEE_DELETE,

    /**
     * Auto transaction for license template delete with forceCascade.
     */
    AUTO_LICENSETEMPLATE_DELETE,

    /**
     * Auto transaction for product module delete with forceCascade.
     */
    AUTO_PRODUCTMODULE_DELETE,

    /**
     * Auto transaction for product delete with forceCascade.
     */
    AUTO_PRODUCT_DELETE,

    /**
     * Auto transaction for transfer licenses between licensee.
     */
    AUTO_LICENSES_TRANSFER,

    /**
     * Transaction for update licenses (inactive with PT LM, Subscription).
     */
    SUBSCRIPTION_UPDATE,

    /**
     * Transaction for cancel recurring payment.
     */
    CANCEL_RECURRING_PAYMENT,

    /**
     * Auto transaction for licensee validation.
     */
    AUTO_LICENSEE_VALIDATE,

    /**
     * Transaction for a recurring payment.
     */
    RECURRING_PAYMENT,

    /**
     * Transaction for licenses obtained from a bundle.
     */
    OBTAIN_BUNDLE,

    /** A value this client does not know. It is never sent. */
    UNKNOWN
  };
  inline const char* transactionSourceToString(TransactionSource v)
  {
    switch (v)
    {
      case TransactionSource::SHOP:                          return "SHOP";
      case TransactionSource::AUTO_LICENSE_CREATE:           return "AUTO_LICENSE_CREATE";
      case TransactionSource::AUTO_LICENSE_UPDATE:           return "AUTO_LICENSE_UPDATE";
      case TransactionSource::AUTO_LICENSE_DELETE:           return "AUTO_LICENSE_DELETE";
      case TransactionSource::AUTO_LICENSEE_CREATE:          return "AUTO_LICENSEE_CREATE";
      case TransactionSource::AUTO_LICENSEE_DELETE:          return "AUTO_LICENSEE_DELETE";
      case TransactionSource::AUTO_LICENSETEMPLATE_DELETE:   return "AUTO_LICENSETEMPLATE_DELETE";
      case TransactionSource::AUTO_PRODUCTMODULE_DELETE:     return "AUTO_PRODUCTMODULE_DELETE";
      case TransactionSource::AUTO_PRODUCT_DELETE:           return "AUTO_PRODUCT_DELETE";
      case TransactionSource::AUTO_LICENSES_TRANSFER:        return "AUTO_LICENSES_TRANSFER";
      case TransactionSource::SUBSCRIPTION_UPDATE:           return "SUBSCRIPTION_UPDATE";
      case TransactionSource::CANCEL_RECURRING_PAYMENT:      return "CANCEL_RECURRING_PAYMENT";
      case TransactionSource::AUTO_LICENSEE_VALIDATE:        return "AUTO_LICENSEE_VALIDATE";
      case TransactionSource::RECURRING_PAYMENT:             return "RECURRING_PAYMENT";
      case TransactionSource::OBTAIN_BUNDLE:                 return "OBTAIN_BUNDLE";
      case TransactionSource::UNKNOWN:                       return "";
      default:                            return "[Unknown TransactionSource]";
    }
  }
  inline TransactionSource stringToTransactionSource(const String_t& v)
  {
    if (std::string(v) == "SHOP")                     return TransactionSource::SHOP;
    else if (std::string(v) == "AUTO_LICENSE_CREATE") return TransactionSource::AUTO_LICENSE_CREATE;
    else if (std::string(v) == "AUTO_LICENSE_UPDATE") return TransactionSource::AUTO_LICENSE_UPDATE;
    else if (std::string(v) == "AUTO_LICENSE_DELETE") return TransactionSource::AUTO_LICENSE_DELETE;
    else if (std::string(v) == "AUTO_LICENSEE_CREATE") return TransactionSource::AUTO_LICENSEE_CREATE;
    else if (std::string(v) == "AUTO_LICENSEE_DELETE") return TransactionSource::AUTO_LICENSEE_DELETE;
    else if (std::string(v) == "AUTO_LICENSETEMPLATE_DELETE") return TransactionSource::AUTO_LICENSETEMPLATE_DELETE;
    else if (std::string(v) == "AUTO_PRODUCTMODULE_DELETE") return TransactionSource::AUTO_PRODUCTMODULE_DELETE;
    else if (std::string(v) == "AUTO_PRODUCT_DELETE") return TransactionSource::AUTO_PRODUCT_DELETE;
    else if (std::string(v) == "AUTO_LICENSES_TRANSFER") return TransactionSource::AUTO_LICENSES_TRANSFER;
    else if (std::string(v) == "SUBSCRIPTION_UPDATE") return TransactionSource::SUBSCRIPTION_UPDATE;
    else if (std::string(v) == "CANCEL_RECURRING_PAYMENT") return TransactionSource::CANCEL_RECURRING_PAYMENT;
    else if (std::string(v) == "AUTO_LICENSEE_VALIDATE") return TransactionSource::AUTO_LICENSEE_VALIDATE;
    else if (std::string(v) == "RECURRING_PAYMENT") return TransactionSource::RECURRING_PAYMENT;
    else if (std::string(v) == "OBTAIN_BUNDLE") return TransactionSource::OBTAIN_BUNDLE;
    else return TransactionSource::UNKNOWN;
  }
  enum class LicenseTypeEnum {
    /**
     * licenseType: Feature.
     */
    FEATURE,

    /**
     * licenseType: TimeVolume.
     */
    TIMEVOLUME,

    /**
     * licenseType: Floating.
     */
    FLOATING,

    /**
     * licenseType: Quantity.
     */
    QUANTITY,

    /** A value this client does not know. It is never sent. */
    UNKNOWN
  };
  inline const char* licenseTypeToString(LicenseTypeEnum v)
  {
    switch (v)
    {
      case LicenseTypeEnum::FEATURE:    return "FEATURE";
      case LicenseTypeEnum::TIMEVOLUME: return "TIMEVOLUME";
      case LicenseTypeEnum::FLOATING:   return "FLOATING";
      case LicenseTypeEnum::QUANTITY:   return "QUANTITY";
      case LicenseTypeEnum::UNKNOWN:    return "";
      default:                      return "[Unknown LicenseType]";
    }
  }
  inline LicenseTypeEnum stringToLicenseType(const String_t& v)
  {
    if (std::string(v) == "FEATURE")          return LicenseTypeEnum::FEATURE;
    else if (std::string(v) == "TIMEVOLUME")  return LicenseTypeEnum::TIMEVOLUME;
    else if (std::string(v) == "FLOATING")    return LicenseTypeEnum::FLOATING;
    else if (std::string(v) == "QUANTITY")    return LicenseTypeEnum::QUANTITY;
    else return LicenseTypeEnum::UNKNOWN;
  }

  inline std::string join(const std::list<String_t>& list, const std::string delimiter) {
      std::ostringstream oss;
      if (!list.empty()) {
          for (auto it = list.begin(); it != list.end(); ++it) {
              oss << it->toString();

              if (std::next(it) != list.end()) {
                  oss << delimiter;
              }
          }
      }

      return oss.str();
  }

  inline std::list<String_t> split(const String_t& str, const std::string& delimiter) {
      std::list<String_t> result;
      if (str.toString().length() > 0) {
          std::istringstream stream(str.toString());
          std::string item;

          while (std::getline(stream, item, delimiter[0])) {
              item.erase(item.find_last_not_of(" \t\r\n") + 1);
              item.erase(0, item.find_first_not_of(" \t\r\n"));

              result.push_back(item);
          }
      }

      return result;
  }
}  // namespace netlicensing

#endif  // __DATATYPES_H__
