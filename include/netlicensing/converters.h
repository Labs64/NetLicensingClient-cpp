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
// A string field is sent only if it was set, so that an update leaves the other fields as they are.

namespace netlicensing {

  inline void addIfSet(parameters_type& params, const char* name, const String_t& value) {
    if (value()) {
      params.push_back(std::make_pair(name, value.toString()));
    }
  }

  inline void addIfNotEmpty(parameters_type& params, const char* name, const std::string& value) {
    if (!value.empty()) {
      params.push_back(std::make_pair(name, value));
    }
  }

  template<typename T>
  parameters_type toParametersList(T value);

  template<>
  inline parameters_type toParametersList<BaseEntity>(BaseEntity value) {
    parameters_type params;
    addIfSet(params, NUMBER, value.getNumber());
    params.push_back(std::make_pair(ACTIVE, value.getActive().toString()));
    for (const auto& prop : value.getProperties()) {
      params.push_back(std::make_pair(prop.first, prop.second.toString()));
    }
    return params;
  }

  template<>
  inline parameters_type toParametersList<Product>(Product value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    addIfSet(params, VERSION, value.getVersion());
    params.push_back(std::make_pair(LICENSEE_AUTO_CREATE, value.getLicenseeAutoCreate().toString()));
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
    params.push_back(std::make_pair(LICENSE_TYPE, licenseTypeToString(value.getLicenseType())));
    params.push_back(std::make_pair(PRICE, value.getPrice().toString()));
    addIfNotEmpty(params, CURRENCY, currencyToString(value.getCurrency()));
    params.push_back(std::make_pair(AUTOMATIC, value.getAutomatic().toString()));
    params.push_back(std::make_pair(HIDDEN, value.getHidden().toString()));
    params.push_back(std::make_pair(HIDE_LICENSES, value.getHideLicenses().toString()));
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

  // price and currency of a license are read-only: NetLicensing copies them from the license template
  template<>
  inline parameters_type toParametersList<License>(License value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, NAME, value.getName());
    params.push_back(std::make_pair(HIDDEN, value.getHidden().toString()));
    addIfSet(params, LICENSEE_NUMBER, value.getLicenseeNumber());
    addIfSet(params, LICENSE_TEMPLATE_NUMBER, value.getLicenseTemplateNumber());
    return params;
  }

  template<>
  inline parameters_type toParametersList<Token>(Token value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    addIfSet(params, VENDOR_NUMBER, value.getVendorNumber());
    addIfNotEmpty(params, EXPIRATION_TIME, value.getExpirationTime().toString());
    params.push_back(std::make_pair(TOKEN_TYPE, tokenTypeToString(value.getTokenType())));
    return params;
  }

  template<>
  inline parameters_type toParametersList<Transaction>(Transaction value) {
    parameters_type params = toParametersList<BaseEntity>(value);
    params.push_back(std::make_pair(STATUS, transactionStatusToString(value.getStatus())));
    params.push_back(std::make_pair(SOURCE, transactionSourceToString(value.getSource())));
    params.push_back(std::make_pair(GRAND_TOTAL, value.getGrandTotal().toString()));
    params.push_back(std::make_pair(DISCOUNT, value.getDiscount().toString()));
    addIfNotEmpty(params, CURRENCY, currencyToString(value.getCurrency()));
    addIfNotEmpty(params, DATE_CREATED, value.getDateCreated().toString());
    addIfNotEmpty(params, DATE_CLOSED, value.getDateClosed().toString());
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
    params.push_back(std::make_pair(PRICE, value.getPrice().toString()));
    addIfNotEmpty(params, CURRENCY, currencyToString(value.getCurrency()));
    addIfNotEmpty(params, LICENSE_TEMPLATE_NUMBERS, join(value.getLicenseTemplateNumbers(), ","));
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
