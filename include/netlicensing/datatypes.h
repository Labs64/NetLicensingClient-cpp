#ifndef __DATATYPES_H__
#define __DATATYPES_H__

#include <stdint.h>
#include <iterator>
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

  //Date
  class Date {
    std::string value_i;//TODO(AY): change to real date

  public:
    Date(const std::string& value) {
        value_i = value;
    }
    Date() {
      value_i = "";
    }
    std::string toString() const {
      return value_i;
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
