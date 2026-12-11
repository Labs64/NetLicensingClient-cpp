#ifndef __TRANSACTION_H__
#define __TRANSACTION_H__

#include <list>

#include "netlicensing/constants.h"
#include "netlicensing/entity.h"

namespace netlicensing {

  /**
   * Link between a transaction and one of its licenses.
   */
  class LicenseTransactionJoin {
    String_t licenseNumber_i;
    String_t transactionNumber_i;

  public:
    void setLicenseNumber(const String_t& licenseNumber) {
      licenseNumber_i = licenseNumber;
    }

    const String_t& getLicenseNumber() const {
      return licenseNumber_i;
    }

    void setTransactionNumber(const String_t& transactionNumber) {
      transactionNumber_i = transactionNumber;
    }

    const String_t& getTransactionNumber() const {
      return transactionNumber_i;
    }
  };

  class Transaction : public BaseEntity {
  private:
    Optional<TransactionStatus> status_i;
    Optional<TransactionSource> source_i;
    Decimal_t grandTotal_i;
    Decimal_t discount_i;
    Currency currency_i;
    Date dateCreated_i;
    Date dateClosed_i;
    std::list<LicenseTransactionJoin> licenseTransactionJoins_i;

  public:
    Transaction() : status_i(), source_i(), grandTotal_i(),
    discount_i(), currency_i(), dateCreated_i(), dateClosed_i() { }

    void setStatus(const TransactionStatus status) {
      status_i = status;
    }

    TransactionStatus getStatus() const {
      return status_i;
    }

    void setSource(const TransactionSource source) {
      source_i = source;
    }

    TransactionSource getSource() const {
      return source_i;
    }

    void setGrandTotal(const FixedPoint& grandTotal) {
      grandTotal_i = grandTotal;
    }

    FixedPoint getGrandTotal() const {
      return grandTotal_i;
    }

    bool isStatusSet() const {
      return status_i();
    }

    bool isSourceSet() const {
      return source_i();
    }

    bool isGrandTotalSet() const {
      return grandTotal_i();
    }

    bool isDiscountSet() const {
      return discount_i();
    }

    void setDiscount(const FixedPoint& discount) {
      discount_i = discount;
    }

    FixedPoint getDiscount() const {
      return discount_i;
    }

    void setCurrency(const Currency currency) {
      currency_i = currency;
    }

    Currency getCurrency() const {
      return currency_i;
    }

    void setDateCreated(const Date& dateCreated) {
      dateCreated_i = dateCreated;
    }

    const Date& getDateCreated() const {
      return dateCreated_i;
    }

    void setDateClosed(const Date& dateClosed) {
      dateClosed_i = dateClosed;
    }

    const Date& getDateClosed() const {
      return dateClosed_i;
    }

    /** Licenses of the transaction. Filled from responses; not sent on create or update. */
    const std::list<LicenseTransactionJoin>& getLicenseTransactionJoins() const {
      return licenseTransactionJoins_i;
    }

    void addLicenseTransactionJoin(const LicenseTransactionJoin& join) {
      licenseTransactionJoins_i.push_back(join);
    }

    std::string toString() const {
      std::string number(getNumber());
      Boolean_t active(getActive());
      std::string status(transactionStatusToString(getStatus()));
      std::string source(transactionSourceToString(getSource()));
      std::string grandTotal(getGrandTotal().toString());
      std::string discount(getDiscount().toString());
      std::string currency(currencyToString(getCurrency()));
      std::string dateCreated(getDateCreated().toString());
      std::string dateClosed(getDateClosed().toString());

      std::stringstream ss;
      ss << "Transaction [";
      ss << NUMBER << ": " << number << ", ";
      ss << ACTIVE << ": " << active.toString() << ", ";
      ss << STATUS << ": " << status << ", ";
      ss << SOURCE << ": " << source << ", ";
      ss << GRAND_TOTAL << ": " << grandTotal << ", ";
      ss << DISCOUNT << ": " << discount << ", ";
      ss << CURRENCY << ": " << currency << ", ";
      ss << DATE_CREATED << ": " << dateCreated << ", ";
      ss << DATE_CLOSED << ": " << dateClosed;

      for (const auto& pair : getProperties()) {
          ss << ", " << pair.first << ": " << pair.second.toString();
      }

      ss << "]";
      return ss.str();
    }
  };

}

#endif // __TRANSACTION_H__
