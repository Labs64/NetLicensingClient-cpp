#include "netlicensing/netlicensing.h"

#include <cstdio>
#include <ctime>

// Each service function maps to one operation of the NetLicensing REST API.
// Reference: https://netlicensing.io/wiki/restful-api

namespace netlicensing {

namespace {

  template<typename T>
  T getItem(Context& ctx, const std::string& number) {
    StandardMapper<T> mapper;
    netlicensing::get(ctx, mapper, number);
    return single_item(mapper);
  }

  template<typename T>
  T createItem(Context& ctx, const T& item, const parameters_type& extra = parameters_type()) {
    StandardMapper<T> mapper;
    update_create(ctx, mapper, std::string(), item, extra);
    return single_item(mapper);
  }

  template<typename T>
  T updateItem(Context& ctx, const std::string& number, const T& item,
               const parameters_type& extra = parameters_type()) {
    StandardMapper<T> mapper;
    update_create(ctx, mapper, number, item, extra);
    return single_item(mapper);
  }

  template<typename T>
  Page<T> listItems(Context& ctx, const std::string& filter) {
    StandardMapper<T> mapper;
    netlicensing::list(ctx, mapper, filter);
    return mapper.getPage();
  }

  std::string path(const std::string& first, const std::string& number, const std::string& last) {
    return first + "/" + escape_string(number) + "/" + last;
  }

  // Days since 1970-01-01 of a date of the proleptic Gregorian calendar (H. Hinnant's algorithm)
  long long daysFromCivil(long long y, unsigned m, unsigned d) {
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
  }

  // Parses an ISO 8601 UTC time such as "2026-12-09T10:36:44.642Z". Returns 0 if it can not.
  time_t parseUtc(const std::string& value) {
    int year, month, day, hour, minute, second;
    if (std::sscanf(value.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d", &year, &month, &day, &hour, &minute, &second) != 6
        || month < 1 || month > 12 || day < 1 || day > 31) {
      return 0;
    }
    long long days = daysFromCivil(year, static_cast<unsigned>(month), static_cast<unsigned>(day));
    return static_cast<time_t>(days * 86400 + hour * 3600 + minute * 60 + second);
  }

  parameters_type toParameters(const ValidationParameters& validationParameters) {
    parameters_type params;

    if (!validationParameters.getProductNumber().toString().empty()) {
      params.push_back(std::make_pair(PRODUCT_NUMBER, validationParameters.getProductNumber().toString()));
    }
    if (validationParameters.isDryRun()) {
      params.push_back(std::make_pair(DRY_RUN, "true"));
    }
    if (validationParameters.isForOfflineUse()) {
      params.push_back(std::make_pair(FOR_OFFLINE_USE, "true"));
    }

    for (const auto& property : validationParameters.getLicenseeProperties()) {
      params.push_back(std::make_pair(property.first, property.second));
    }

    // productModuleNumber0, name0, ..., productModuleNumber1, name1, ...: one index per module
    int index = 0;
    for (const auto& module : validationParameters.getParameters()) {
      const std::string suffix = std::to_string(index++);
      params.push_back(std::make_pair(PRODUCT_MODULE_NUMBER + suffix, module.first));
      for (const auto& parameter : module.second) {
        params.push_back(std::make_pair(parameter.first + suffix, parameter.second));
      }
    }
    return params;
  }

  std::string validatePath(const std::string& licenseeNumber) {
    return path(LICENSEE_ENDPOINT_PATH, licenseeNumber, ENDPOINT_PATH_VALIDATE);
  }

}  // namespace

  // ------------------------------------------------------------------ Product
  // https://netlicensing.io/wiki/product-services

  Product ProductService::create(Context& ctx, const Product& product) {
    return createItem(ctx, product);
  }

  Product ProductService::get(Context& ctx, const std::string& productNumber) {
    return getItem<Product>(ctx, productNumber);
  }

  Product ProductService::update(Context& ctx, const std::string& productNumber, const Product& product) {
    return updateItem(ctx, productNumber, product);
  }

  void ProductService::del(Context& ctx, const std::string& productNumber, bool forceCascade) {
    netlicensing::del<Product>(ctx, productNumber, forceCascade);
  }

  Page<Product> ProductService::list(Context& ctx, const std::string& filter) {
    return listItems<Product>(ctx, filter);
  }

  LicenseTemplate ProductService::resolveDiscount(Context& ctx, const std::string& productNumber,
                                                  const std::string& promoCode, const std::string& cartTotal) {
    parameters_type params;
    if (!cartTotal.empty()) {
      params.push_back(std::make_pair(CART_TOTAL, cartTotal));
    }
    const std::string endpoint = path(PRODUCT_ENDPOINT_PATH, productNumber, ENDPOINT_PATH_DISCOUNT) + "/" +
        escape_string(promoCode) + "/" + ENDPOINT_PATH_RESOLVE;

    long http_code = 0;
    std::string res = ctx.post(endpoint, params, http_code);
    StandardMapper<LicenseTemplate> mapper;
    map_response(mapper, http_code, res);
    return single_item(mapper);
  }

  // ------------------------------------------------------------ ProductModule
  // https://netlicensing.io/wiki/product-module-services

  ProductModule ProductModuleService::create(Context& ctx, const ProductModule& productModule) {
    return createItem(ctx, productModule);
  }

  ProductModule ProductModuleService::get(Context& ctx, const std::string& productModuleNumber) {
    return getItem<ProductModule>(ctx, productModuleNumber);
  }

  Page<ProductModule> ProductModuleService::list(Context& ctx, const std::string& filter) {
    return listItems<ProductModule>(ctx, filter);
  }

  ProductModule ProductModuleService::update(Context& ctx, const std::string& productModuleNumber,
                                             const ProductModule& productModule) {
    return updateItem(ctx, productModuleNumber, productModule);
  }

  void ProductModuleService::del(Context& ctx, const std::string& productModuleNumber, bool forceCascade) {
    netlicensing::del<ProductModule>(ctx, productModuleNumber, forceCascade);
  }

  // ---------------------------------------------------------- LicenseTemplate
  // https://netlicensing.io/wiki/license-template-services

  LicenseTemplate LicenseTemplateService::create(Context& ctx, const LicenseTemplate& licenseTemplate) {
    return createItem(ctx, licenseTemplate);
  }

  LicenseTemplate LicenseTemplateService::get(Context& ctx, const std::string& licenseTemplateNumber) {
    return getItem<LicenseTemplate>(ctx, licenseTemplateNumber);
  }

  Page<LicenseTemplate> LicenseTemplateService::list(Context& ctx, const std::string& filter) {
    return listItems<LicenseTemplate>(ctx, filter);
  }

  LicenseTemplate LicenseTemplateService::update(Context& ctx, const std::string& licenseTemplateNumber,
                                                 const LicenseTemplate& licenseTemplate) {
    return updateItem(ctx, licenseTemplateNumber, licenseTemplate);
  }

  void LicenseTemplateService::del(Context& ctx, const std::string& licenseTemplateNumber, bool forceCascade) {
    netlicensing::del<LicenseTemplate>(ctx, licenseTemplateNumber, forceCascade);
  }

  // ----------------------------------------------------------------- Licensee
  // https://netlicensing.io/wiki/licensee-services

  Licensee LicenseeService::create(Context& ctx, const Licensee& licensee) {
    return createItem(ctx, licensee);
  }

  Licensee LicenseeService::get(Context& ctx, const std::string& licenseeNumber) {
    return getItem<Licensee>(ctx, licenseeNumber);
  }

  Licensee LicenseeService::update(Context& ctx, const std::string& number, const Licensee& licensee) {
    return updateItem(ctx, number, licensee);
  }

  void LicenseeService::del(Context& ctx, const std::string& licenseeNumber, bool forceCascade) {
    netlicensing::del<Licensee>(ctx, licenseeNumber, forceCascade);
  }

  Page<Licensee> LicenseeService::list(Context& ctx, const std::string& filter) {
    return listItems<Licensee>(ctx, filter);
  }

  ValidationResult LicenseeService::validate(Context& ctx,
    const std::string& licenseeNumber,
    const std::string& productNumber,
    const std::string& licenseeName,
    const parameters_type& validationParameters) {
    ValidationParameters vp;
    vp.setProductNumber(productNumber);
    vp.setLicenseeName(licenseeName);
    for (const auto& parameter : validationParameters) {
      vp.setLicenseeProperty(parameter.first, parameter.second);
    }
    return LicenseeService::validate(ctx, licenseeNumber, vp);
  }

  /**
   * Validates the licensee. With several product modules, the parameters of each module get the
   * same index suffix: productModuleNumber0, sessionId0, productModuleNumber1, ...
   */
  ValidationResult LicenseeService::validate(Context& ctx,
    const std::string& licenseeNumber,
    const ValidationParameters& validationParameters) {
    long http_code = 0;
    std::string res = ctx.post(validatePath(licenseeNumber), toParameters(validationParameters), http_code);

    ValidationResult validationResult;
    ValidationResultMapper mapper(validationResult);
    map_response(mapper, http_code, res);

    Json::Value root;
    if (parse_json(res, root) && root["ttl"].isString()) {
      validationResult.setTtl(parseUtc(root["ttl"].asString()));
    }
    return validationResult;
  }

  std::string LicenseeService::retrieveValidationFile(Context& ctx, const std::string& licenseeNumber,
                                                      const ValidationParameters& validationParameters) {
    long http_code = 0;
    std::string res = ctx.post(validatePath(licenseeNumber), toParameters(validationParameters),
                               http_code, "application/xml");
    check_response(http_code, res);
    return res;
  }

  void LicenseeService::transfer(Context& ctx, const std::string& licenseeNumber, const std::string& sourceLicenseeNumber) {
    parameters_type params;
    if (!sourceLicenseeNumber.empty()) {
      params.push_back(std::make_pair(SOURCE_LICENSEE_NUMBER, sourceLicenseeNumber));
    }

    long http_code = 0;
    std::string res = ctx.post(path(LICENSEE_ENDPOINT_PATH, licenseeNumber, ENDPOINT_PATH_TRANSFER), params, http_code);
    check_response(http_code, res);
  }

  // ------------------------------------------------------------------ License
  // https://netlicensing.io/wiki/license-services

  License LicenseService::create(Context& ctx, const License& license) {
    return createItem(ctx, license);
  }

  License LicenseService::create(Context& ctx, const License& license, const std::string& transactionNumber) {
    parameters_type extra;
    if (!transactionNumber.empty()) extra.push_back(std::make_pair(TRANSACTION_NUMBER, transactionNumber));
    return createItem(ctx, license, extra);
  }

  License LicenseService::get(Context& ctx, const std::string& licenseNumber) {
    return getItem<License>(ctx, licenseNumber);
  }

  License LicenseService::update(Context& ctx, const std::string& number, const License& license) {
    return updateItem(ctx, number, license);
  }

  License LicenseService::update(Context& ctx, const std::string& number, const License& license,
                                 const std::string& transactionNumber) {
    parameters_type extra;
    if (!transactionNumber.empty()) extra.push_back(std::make_pair(TRANSACTION_NUMBER, transactionNumber));
    return updateItem(ctx, number, license, extra);
  }

  void LicenseService::del(Context& ctx, const std::string& licenseNumber, bool forceCascade) {
    netlicensing::del<License>(ctx, licenseNumber, forceCascade);
  }

  Page<License> LicenseService::list(Context& ctx, const std::string& filter) {
    return listItems<License>(ctx, filter);
  }

  // ------------------------------------------------------------ PaymentMethod
  // https://netlicensing.io/wiki/payment-method-services

  PaymentMethod PaymentMethodService::get(Context& ctx, const std::string& number) {
    return getItem<PaymentMethod>(ctx, number);
  }

  PaymentMethod PaymentMethodService::update(Context& ctx, const std::string& number, const PaymentMethod& paymentMethod) {
    return updateItem(ctx, number, paymentMethod);
  }

  Page<PaymentMethod> PaymentMethodService::list(Context& ctx, const std::string& filter) {
    return listItems<PaymentMethod>(ctx, filter);
  }

  // -------------------------------------------------------------------- Token
  // https://netlicensing.io/wiki/token-services

  Token TokenService::create(Context& ctx, const Token& token) {
    return createItem(ctx, token);
  }

  Token TokenService::get(Context& ctx, const std::string& number) {
    return getItem<Token>(ctx, number);
  }

  void TokenService::del(Context& ctx, const std::string& number, bool forceCascade) {
    netlicensing::del<Token>(ctx, number, forceCascade);
  }

  Page<Token> TokenService::list(Context& ctx, const std::string& filter) {
    return listItems<Token>(ctx, filter);
  }

  // -------------------------------------------------------------- Transaction
  // https://netlicensing.io/wiki/transaction-services

  Transaction TransactionService::create(Context& ctx, const Transaction& transaction) {
    return createItem(ctx, transaction);
  }

  Transaction TransactionService::update(Context& ctx, const std::string& number, const Transaction& transaction) {
    return updateItem(ctx, number, transaction);
  }

  Transaction TransactionService::get(Context& ctx, const std::string& number) {
    return getItem<Transaction>(ctx, number);
  }

  Page<Transaction> TransactionService::list(Context& ctx, const std::string& filter) {
    return listItems<Transaction>(ctx, filter);
  }

  void TransactionService::sendOrderConfirmation(Context& ctx, const std::string& number) {
    long http_code = 0;
    std::string res = ctx.get(path(TRANSACTION_ENDPOINT_PATH, number, ENDPOINT_PATH_SEND_ORDER_CONFIRMATION),
                              parameters_type(), http_code);
    check_response(http_code, res);
  }

  // ------------------------------------------------------------------ Utility
  // https://netlicensing.io/wiki/utility-services

  std::list<Country> UtilityService::listCountries(Context& ctx) {
    return listItems<Country>(ctx, "");
  }

  std::list<LicensingModel> UtilityService::listLicensingModels(Context& ctx) {
    return listItems<LicensingModel>(ctx, "");
  }

  std::list<LicenseType> UtilityService::listLicenseTypes(Context& ctx) {
    return listItems<LicenseType>(ctx, "");
  }

  std::list<std::string> UtilityService::listCurrencies(Context& ctx) {
    long http_code = 0;
    std::string res = ctx.get(std::string(UTILITY_ENDPOINT_PATH) + "/" + ENDPOINT_PATH_CURRENCIES, parameters_type(), http_code);
    CompositionMapper mapper("Currency");
    map_response(mapper, http_code, res);

    std::list<std::string> currencies;
    for (const Composition& currency : mapper.getItems()) {
      std::shared_ptr<std::string> name = currency.get(NAME);
      if (name) currencies.push_back(*name);
    }
    return currencies;
  }

  // ------------------------------------------------------------------- Bundle
  // https://netlicensing.io/wiki/bundle-services

  Bundle BundleService::create(Context& ctx, const Bundle& bundle) {
    return createItem(ctx, bundle);
  }

  Bundle BundleService::get(Context& ctx, const std::string& bundleNumber) {
    return getItem<Bundle>(ctx, bundleNumber);
  }

  Bundle BundleService::update(Context& ctx, const std::string& bundleNumber, const Bundle& bundle) {
    return updateItem(ctx, bundleNumber, bundle);
  }

  void BundleService::del(Context& ctx, const std::string& bundleNumber, bool /*forceCascade*/) {
    netlicensing::del<Bundle>(ctx, bundleNumber, false);
  }

  Page<Bundle> BundleService::list(Context& ctx, const std::string& filter) {
    return listItems<Bundle>(ctx, filter);
  }

  std::list<License> BundleService::obtain(Context& ctx, const std::string& bundleNumber,
                                           const std::string& licenseeNumber, const std::string& transactionNumber) {
    parameters_type params;
    params.push_back(std::make_pair(LICENSEE_NUMBER, licenseeNumber));
    if (!transactionNumber.empty()) {
      params.push_back(std::make_pair(TRANSACTION_NUMBER, transactionNumber));
    }

    long http_code = 0;
    std::string res = ctx.post(path(BUNDLE_ENDPOINT_PATH, bundleNumber, ENDPOINT_PATH_OBTAIN), params, http_code);
    StandardMapper<License> mapper;
    map_response(mapper, http_code, res);
    return mapper.getItems();
  }

  // ------------------------------------------------------------- Notification
  // https://netlicensing.io/wiki/notifications

  Notification NotificationService::create(Context& ctx, const Notification& notification) {
    return createItem(ctx, notification);
  }

  Notification NotificationService::get(Context& ctx, const std::string& number) {
    return getItem<Notification>(ctx, number);
  }

  Notification NotificationService::update(Context& ctx, const std::string& number, const Notification& notification) {
    return updateItem(ctx, number, notification);
  }

  void NotificationService::del(Context& ctx, const std::string& number) {
    netlicensing::del<Notification>(ctx, number, false);
  }

  Page<Notification> NotificationService::list(Context& ctx, const std::string& filter) {
    return listItems<Notification>(ctx, filter);
  }

  // ----------------------------------------------------------- LicensingModel
  // https://netlicensing.io/wiki/pricing-table

  std::string LicensingModelService::renderPricingTable(Context& ctx, const std::string& productModuleNumber) {
    parameters_type params;
    params.push_back(std::make_pair(PRODUCT_MODULE_NUMBER, productModuleNumber));
    const std::string endpoint = std::string(LICENSING_MODEL_ENDPOINT_PATH) + "/" + ENDPOINT_PATH_PRICING_TABLE_RENDER;

    long http_code = 0;
    std::string res = ctx.get(endpoint, params, http_code, "text/html");
    check_response(http_code, res);
    return res;
  }

  // ---------------------------------------------------------------- Reporting
  // https://netlicensing.io/wiki/reporting

  Composition ReportingService::getReport(Context& ctx, const std::string& reportName, const std::string& filter) {
    parameters_type params;
    if (!filter.empty()) {
      params.push_back(std::make_pair(FILTER, filter));
    }

    long http_code = 0;
    std::string res = ctx.get(std::string(REPORTING_ENDPOINT_PATH) + "/" + escape_string(reportName), params, http_code);
    CompositionMapper mapper("Chart");
    map_response(mapper, http_code, res);
    if (mapper.getItems().empty()) {
      throw RestException(mapper.getInfos(), static_cast<int>(http_code));
    }
    return mapper.getItems().front();
  }
}
