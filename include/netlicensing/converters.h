#ifndef __CONVERTERS_H__
#define __CONVERTERS_H__

#include "netlicensing/constants.h"
#include "netlicensing/datatypes.h"
#include "netlicensing/entity.h"
#include "netlicensing/licensee.h"
#include "netlicensing/product.h"
#include "netlicensing/product_module.h"
#include "netlicensing/license_template.h"
#include "netlicensing/license.h"
#include "netlicensing/payment_method.h"
#include "netlicensing/token.h"
#include "netlicensing/transaction.h"
#include "netlicensing/licensing_model.h"
#include "netlicensing/license_type.h"
#include "netlicensing/bundle.h"
#include "netlicensing/notification.h"

// toParametersList turns an entity into the form fields of a create or update request.
// A field is sent only if it was set (or read from the server), so that an update leaves the other fields as they
// are. NetLicensing keeps the value of an omitted field, or takes it from the license template. Properties the
// server owns (inUse, productModuleName) are never sent back.

namespace netlicensing {

  inline void addIfSet(parameters_type& params, const char* name, const String_t& value) {
    if (value()) {
      params.push_back(std::make_pair(name, value.toString()));
    }
  }

  inline void addIfSet(parameters_type& params, const char* name, const Boolean_t& value) {
    if (value()) {
      params.push_back(std::make_pair(name, value.toString()));
    }
  }

  inline void addIfSet(parameters_type& params, const char* name, const Decimal_t& value) {
    if (value()) {
      params.push_back(std::make_pair(name, value.toString()));
    }
  }

  inline bool isReadOnlyProperty(const std::string& name) {
    return name == IN_USE || name == PRODUCT_MODULE_NAME;
  }

  inline void addIfNotEmpty(parameters_type& params, const char* name, const std::string& value) {
    if (!value.empty()) {
      params.push_back(std::make_pair(name, value));
    }
  }

  // drops a field that a response left among the entity's properties
  inline void removeParam(parameters_type& params, const std::string& name) {
    for (auto it = params.begin(); it != params.end();) {
      it = it->first == name ? params.erase(it) : std::next(it);
    }
  }

  template<typename T>
  parameters_type toParametersList(T value);

  template<>
  inline parameters_type toParametersList<BaseEntity>(BaseEntity value) {
    parameters_type params;
    addIfSet(params, NUMBER, value.getNumber());
    if (value.isActiveSet()) {
      params.push_back(std::make_pair(ACTIVE, value.getActive().toString()));
    }
    for (const auto& prop : value.getProperties()) {
      if (!isReadOnlyProperty(prop.first)) {
        params.push_back(std::make_pair(prop.first, prop.second.toString()));
      }
    }
    return params;
  }

  template<>
  inline parameters_type toParametersList<Product>(Product value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    addIfSet(params, VERSION, value.getVersion());
    addIfSet(params, LICENSEE_AUTO_CREATE, value.getLicenseeAutoCreate());
    addIfSet(params, DESCRIPTION, value.getDescription());
    addIfSet(params, LICENSING_INFO, value.getLicensingInfo());

    if (!value.getDiscounts().empty()) {
      for (const ProductDiscount& discount : value.getDiscounts()) {
        params.push_back(std::make_pair(DISCOUNT, discount.toString()));
      }
    } else if (value.isProductDiscountsToched()) {
      // an empty discount removes all discounts of the product
      params.push_back(std::make_pair(DISCOUNT, ""));
    }

    return params;
  }

  template<>
  inline parameters_type toParametersList<ProductModule>(ProductModule value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    addIfSet(params, PRODUCT_NUMBER, value.getProductNumber());
    addIfSet(params, LICENSING_MODEL, value.getLicensingModel());
    return params;
  }

  template<>
  inline parameters_type toParametersList<LicenseTemplate>(LicenseTemplate value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    addIfSet(params, PRODUCT_MODULE_NUMBER, value.getProductModuleNumber());
    if (value.isLicenseTypeSet()) {
      addIfNotEmpty(params, LICENSE_TYPE, licenseTypeToString(value.getLicenseType()));
    }
    if (value.isPriceSet()) {
      params.push_back(std::make_pair(PRICE, value.getPrice().toString()));
    }
    addIfNotEmpty(params, CURRENCY, currencyToString(value.getCurrency()));
    addIfSet(params, AUTOMATIC, value.getAutomatic());
    addIfSet(params, HIDDEN, value.getHidden());
    addIfSet(params, HIDE_LICENSES, value.getHideLicenses());
    return params;
  }

  template<>
  inline parameters_type toParametersList<Licensee>(Licensee value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    addIfSet(params, PRODUCT_NUMBER, value.getProductNumber());
    return params;
  }

  template<>
  inline parameters_type toParametersList<PaymentMethod>(PaymentMethod value) {
    return toParametersList<BaseEntity>(value);
  }

  // price, currency and productModuleNumber of a license are read-only: NetLicensing takes them from the license template
  template<>
  inline parameters_type toParametersList<License>(License value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    addIfSet(params, HIDDEN, value.getHidden());  // omitted: taken from the license template
    addIfSet(params, LICENSEE_NUMBER, value.getLicenseeNumber());
    addIfSet(params, LICENSE_TEMPLATE_NUMBER, value.getLicenseTemplateNumber());
    removeParam(params, PRODUCT_MODULE_NUMBER);
    return params;
  }

  template<>
  inline parameters_type toParametersList<Token>(Token value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    // NetLicensing sets these; vendorNumber comes from the credentials
    removeParam(params, TOKEN_PROP_VENDORNUMBER);
    removeParam(params, TOKEN_PROP_SHOP_URL);
    removeParam(params, TOKEN_PROP_CUSTOMER_PORTAL_URL);
    removeParam(params, "oAuth");
    addIfNotEmpty(params, EXPIRATION_TIME, value.getExpirationTime().toString());
    addIfNotEmpty(params, TOKEN_TYPE, tokenTypeToString(value.getTokenType()));
    return params;
  }

  template<>
  inline parameters_type toParametersList<Transaction>(Transaction value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    if (value.isStatusSet()) {
      addIfNotEmpty(params, STATUS, transactionStatusToString(value.getStatus()));
    }
    if (value.isSourceSet()) {
      addIfNotEmpty(params, SOURCE, transactionSourceToString(value.getSource()));
    }
    if (value.isGrandTotalSet()) {
      params.push_back(std::make_pair(GRAND_TOTAL, value.getGrandTotal().toString()));
    }
    if (value.isDiscountSet()) {
      params.push_back(std::make_pair(DISCOUNT, value.getDiscount().toString()));
    }
    addIfNotEmpty(params, CURRENCY, currencyToString(value.getCurrency()));
    // NetLicensing sets dateCreated and dateClosed and ignores them in requests
    return params;
  }

  template<>
  inline parameters_type toParametersList<LicensingModel>(LicensingModel value) {
    parameters_type params;
    params.push_back(std::make_pair(NAME, value.getName().toString()));
    return params;
  }

  template<>
  inline parameters_type toParametersList<LicenseType>(LicenseType value) {
    parameters_type params;
    params.push_back(std::make_pair(NAME, value.getName().toString()));
    return params;
  }

  template<>
  inline parameters_type toParametersList<Bundle>(Bundle value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    addIfSet(params, DESCRIPTION, value.getDescription());
    if (value.isPriceSet()) {
      params.push_back(std::make_pair(PRICE, value.getPrice().toString()));
    }
    addIfNotEmpty(params, CURRENCY, currencyToString(value.getCurrency()));
    addIfNotEmpty(params, LICENSE_TEMPLATE_NUMBERS, join(value.getLicenseTemplateNumbers(), ","));
    // NetLicensing derives these from the license templates
    removeParam(params, PRODUCT_NUMBER);
    removeParam(params, STALE_LICENSE_TEMPLATE_NUMBERS);
    return params;
  }

  template<>
  inline parameters_type toParametersList<Notification>(Notification value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    addIfNotEmpty(params, NOTIFICATION_EVENTS, join(value.getEvents(), ","));
    addIfSet(params, NOTIFICATION_PROTOCOL, value.getProtocol());
    addIfSet(params, NOTIFICATION_ENDPOINT, value.getEndpoint());
    addIfSet(params, NOTIFICATION_PAYLOAD, value.getPayload());
    return params;
  }

}  // namespace netlicensing

#endif  // __CONVERTERS_H__
