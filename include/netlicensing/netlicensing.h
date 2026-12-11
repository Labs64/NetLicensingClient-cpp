#ifndef __NETLICENSING_H__
#define __NETLICENSING_H__

#include <list>
#include <string>

#include "netlicensing/context.h"
#include "netlicensing/service.h"
#include "netlicensing/page.h"
#include "netlicensing/product.h"
#include "netlicensing/product_module.h"
#include "netlicensing/license_template.h"
#include "netlicensing/licensee.h"
#include "netlicensing/country.h"
#include "netlicensing/payment_method.h"
#include "netlicensing/exception.h"
#include "netlicensing/validation_result.h"
#include "netlicensing/validation_parameters.h"
#include "netlicensing/token.h"
#include "netlicensing/transaction.h"
#include "netlicensing/licensing_model.h"
#include "netlicensing/bundle.h"
#include "netlicensing/notification.h"

// The services of the NetLicensing REST API: https://netlicensing.io/wiki/restful-api
//
// Every call throws RestException when NetLicensing reports an error, and ServiceException when
// NetLicensing could not be reached. A list filter is a ";"-separated list of key=value pairs, for
// example "page=0;items=50"; pass an empty string for the first page with default settings.

namespace netlicensing {

class ProductService {
 public:
  static Product get(Context& ctx, const std::string& productNumber);
  static Product create(Context& ctx, const Product&);
  static Product update(Context& ctx, const std::string& productNumber, const Product&);
  static void del(Context& ctx, const std::string& productNumber, bool forceCascade);
  static Page<Product> list(Context& ctx, const std::string& filter);
  /**
   * Returns the discount license template that a promo code stands for.
   * cartTotal is optional, a decimal such as "49.90": the promo code's minimum cart total is checked against it.
   */
  static LicenseTemplate resolveDiscount(Context& ctx, const std::string& productNumber,
    const std::string& promoCode, const std::string& cartTotal = std::string());
};

class ProductModuleService {
public:
  static ProductModule get(Context& ctx, const std::string& number);
  static ProductModule create(Context& ctx, const ProductModule&);
  static ProductModule update(Context& ctx, const std::string& number, const ProductModule&);
  static void del(Context& ctx, const std::string& number, bool forceCascade);
  static Page<ProductModule> list(Context& ctx, const std::string& filter);
};

class LicenseTemplateService {
public:
  static LicenseTemplate get(Context& ctx, const std::string& number);
  static LicenseTemplate create(Context& ctx, const LicenseTemplate&);
  static LicenseTemplate update(Context& ctx, const std::string& number, const LicenseTemplate&);
  static void del(Context& ctx, const std::string& number, bool forceCascade);
  static Page<LicenseTemplate> list(Context& ctx, const std::string& filter);
};

class LicenseeService {
 public:
  static Licensee get(Context& ctx, const std::string& licenseeNumber);
  static Licensee create(Context& ctx, const Licensee&);
  static Licensee update(Context& ctx, const std::string& licenseeNumber, const Licensee&);
  static void del(Context& ctx, const std::string& licenseeNumber, bool forceCascade);
  static Page<Licensee> list(Context& ctx, const std::string& filter);
  [[deprecated]] static ValidationResult validate(Context& ctx, const std::string& licenseeNumber,
    const std::string& productNumber = std::string(),
    const std::string& licenseeName = std::string(),
    const parameters_type& validationParameters = parameters_type());
  static ValidationResult validate(Context& ctx, const std::string& licenseeNumber,
    const ValidationParameters& validationParameters);
  /**
   * Validates the licensee and returns the XML response unchanged. Call setForOfflineUse(true) on the
   * parameters to ask for the offline form of the response. This client does not check signatures:
   * it cannot verify the file itself.
   */
  static std::string retrieveValidationFile(Context& ctx, const std::string& licenseeNumber,
    const ValidationParameters& validationParameters);
  /**
   * Moves the licenses of sourceLicenseeNumber to licenseeNumber. The source licensee must be
   * marked for transfer (property PROP_MARKED_FOR_TRANSFER set to "true").
   */
  static void transfer(Context& ctx, const std::string& licenseeNumber, const std::string& sourceLicenseeNumber);
};

class LicenseService {
public:
  static License get(Context& ctx, const std::string& number);
  static License create(Context& ctx, const License&);
  /** Creates a license and links it to an existing transaction. */
  static License create(Context& ctx, const License&, const std::string& transactionNumber);
  static License update(Context& ctx, const std::string& number, const License&);
  /** Updates a license and links the change to an existing transaction. */
  static License update(Context& ctx, const std::string& number, const License&, const std::string& transactionNumber);
  static void del(Context& ctx, const std::string& number, bool forceCascade);
  static Page<License> list(Context& ctx, const std::string& filter);
};

class PaymentMethodService {
public:
  static PaymentMethod get(Context& ctx, const std::string& number);
  static PaymentMethod update(Context& ctx, const std::string& number, const PaymentMethod&);
  static Page<PaymentMethod> list(Context& ctx, const std::string& filter);
};

class TokenService {
public:
  static Token get(Context& ctx, const std::string& number);
  static Token create(Context& ctx, const Token&);
  static void del(Context& ctx, const std::string& number, bool forceCascade);
  static Page<Token> list(Context& ctx, const std::string& filter);
};

class TransactionService {
public:
  static Transaction get(Context& ctx, const std::string& number);
  static Transaction create(Context& ctx, const Transaction&);
  static Transaction update(Context& ctx, const std::string& number, const Transaction&);
  static Page<Transaction> list(Context& ctx, const std::string& filter);
  /** Sends the order confirmation e-mail of the transaction to the customer. */
  static void sendOrderConfirmation(Context& ctx, const std::string& number);
};

class UtilityService {
public:
  static std::list<Country> listCountries(Context& ctx);
  static std::list<LicensingModel> listLicensingModels(Context& ctx);
  static std::list<LicenseType> listLicenseTypes(Context& ctx);
  /** Currency codes NetLicensing accepts, for example "EUR". */
  static std::list<std::string> listCurrencies(Context& ctx);
};

class BundleService {
public:
    static Bundle get(Context& ctx, const std::string& number);
    static Bundle create(Context& ctx, const Bundle&);
    static Bundle update(Context& ctx, const std::string& number, const Bundle&);
    /** forceCascade is ignored: NetLicensing deletes a bundle without its license templates. */
    static void del(Context& ctx, const std::string& number, bool forceCascade);
    static Page<Bundle> list(Context& ctx, const std::string& filter);
    /** Creates the licenses of the bundle for a licensee. transactionNumber is optional. */
    static std::list<License> obtain(Context& ctx, const std::string& bundleNumber, const std::string& licenseeNumber,
      const std::string& transactionNumber = std::string());
};

class NotificationService {
public:
  static Notification get(Context& ctx, const std::string& number);
  static Notification create(Context& ctx, const Notification&);
  static Notification update(Context& ctx, const std::string& number, const Notification&);
  static void del(Context& ctx, const std::string& number);
  static Page<Notification> list(Context& ctx, const std::string& filter);
};

class LicensingModelService {
public:
  /** HTML pricing table of a product module that uses the PricingTable licensing model. */
  static std::string renderPricingTable(Context& ctx, const std::string& productModuleNumber);
};

class ReportingService {
public:
  /**
   * Chart data of a report, for example REPORT_REQUESTS_DAY. The "data" property holds the points
   * as a JSON array. The filter selects the period, for example "start=2026-01-01;end=2026-01-31".
   */
  static Composition getReport(Context& ctx, const std::string& reportName, const std::string& filter = std::string());
};

}

#endif //__NETLICENSING_H__
