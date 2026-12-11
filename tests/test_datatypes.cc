#include <gtest/gtest.h>

#include "netlicensing/converters.h"
#include "netlicensing/exception.h"
#include "netlicensing/validation_parameters.h"

#include "support.h"

// Tests live in the library's namespace: its names then hide global ones of system headers,
// such as FixedPoint (macOS MacTypes.h) or CURRENCY and TOKEN_TYPE (Windows headers).
namespace netlicensing {

namespace {

std::string param(const parameters_type& params, const std::string& name) {
  for (const auto& p : params) {
    if (p.first == name) return p.second;
  }
  return "<missing>";
}

size_t count(const parameters_type& params, const std::string& name) {
  size_t n = 0;
  for (const auto& p : params) {
    if (p.first == name) ++n;
  }
  return n;
}

}  // namespace

TEST(FixedPoint, ParsesAndFormatsTwoDecimals) {
  EXPECT_EQ("12.50", FixedPoint("12.50").toString());
  EXPECT_EQ("12.50", FixedPoint("12.5").toString());
  EXPECT_EQ("12.00", FixedPoint("12").toString());
  EXPECT_EQ("0.05", FixedPoint("0.05").toString());
  EXPECT_EQ("-3.25", FixedPoint("-3.25").toString());
  EXPECT_EQ("1234567.89", FixedPoint("1234567.89").toString());
  EXPECT_EQ("0", FixedPoint("0").toString());
  EXPECT_EQ("0", FixedPoint("0.00").toString());
  EXPECT_EQ("0", FixedPoint().toString());
}

TEST(FixedPoint, RejectsOtherFormats) {
  EXPECT_THROW(FixedPoint(""), MalformedArgumentsException);
  EXPECT_THROW(FixedPoint("abc"), MalformedArgumentsException);
  EXPECT_THROW(FixedPoint("1.234"), MalformedArgumentsException);
  EXPECT_THROW(FixedPoint("1,50"), MalformedArgumentsException);
  EXPECT_THROW(FixedPoint("1."), MalformedArgumentsException);
  EXPECT_THROW(FixedPoint(".5"), MalformedArgumentsException);
}

TEST(Enums, RoundTripAllValuesOfTheSpec) {
  for (const char* v : {"DEFAULT", "APIKEY", "SHOP", "ACTION"}) {
    EXPECT_EQ(v, std::string(tokenTypeToString(stringToTokenType(String_t(v)))));
  }
  for (const char* v : {"SHOP", "AUTO_LICENSE_CREATE", "AUTO_LICENSE_UPDATE", "AUTO_LICENSE_DELETE",
                        "AUTO_LICENSEE_CREATE", "AUTO_LICENSEE_DELETE", "AUTO_LICENSEE_VALIDATE",
                        "AUTO_LICENSETEMPLATE_DELETE", "AUTO_PRODUCTMODULE_DELETE", "AUTO_PRODUCT_DELETE",
                        "AUTO_LICENSES_TRANSFER", "SUBSCRIPTION_UPDATE", "RECURRING_PAYMENT",
                        "CANCEL_RECURRING_PAYMENT", "OBTAIN_BUNDLE"}) {
    EXPECT_EQ(v, std::string(transactionSourceToString(stringToTransactionSource(String_t(v)))));
  }
  for (const char* v : {"PENDING", "CLOSED"}) {
    EXPECT_EQ(v, std::string(transactionStatusToString(stringToTransactionStatus(String_t(v)))));
  }
  for (const char* v : {"FEATURE", "TIMEVOLUME", "FLOATING", "QUANTITY"}) {
    EXPECT_EQ(v, std::string(licenseTypeToString(stringToLicenseType(String_t(v)))));
  }
  for (const char* v : {"EUR", "USD"}) {
    EXPECT_EQ(v, std::string(currencyToString(stringToCurrency(String_t(v)))));
  }
  EXPECT_EQ(Currency::NONE, stringToCurrency(String_t("")));
}

TEST(Strings, SplitAndJoin) {
  std::list<String_t> parts = split(String_t("a, b ,c"), ",");
  ASSERT_EQ(3u, parts.size());
  auto part = parts.begin();
  EXPECT_EQ("a", (part++)->toString());
  EXPECT_EQ("b", (part++)->toString());
  EXPECT_EQ("c", part->toString());
  EXPECT_EQ("a,b,c", join(parts, ","));
  EXPECT_TRUE(split(String_t(""), ",").empty());
  EXPECT_EQ("", join(std::list<String_t>(), ","));
}

TEST(ProductDiscount, FixedAmountAndPercentageReplaceEachOther) {
  ProductDiscount discount;
  discount.setTotalPrice("100.00");
  discount.setCurrency("EUR");
  discount.setAmountPercent("10");
  EXPECT_EQ("100.00;EUR;10%", discount.toString());
  discount.setAmountFix("5.00");
  EXPECT_FALSE(discount.getAmountPercent()());
  EXPECT_EQ("100.00;EUR;5.00", discount.toString());
  discount.setAmountPercent("15");
  EXPECT_FALSE(discount.getAmountFix()());
  EXPECT_EQ("100.00;EUR;15%", discount.toString());
}

TEST(Converters, ProductSendsOnlyTheFieldsThatWereSet) {
  Product product;
  product.setName("Name");
  product.addProperty("custom", "value");
  parameters_type params = toParametersList(product);
  EXPECT_EQ("Name", param(params, NAME));
  EXPECT_EQ("<missing>", param(params, ACTIVE));
  EXPECT_EQ("<missing>", param(params, LICENSEE_AUTO_CREATE));
  EXPECT_EQ("value", param(params, "custom"));
  EXPECT_EQ("<missing>", param(params, NUMBER));
  EXPECT_EQ("<missing>", param(params, VERSION));
  EXPECT_EQ("<missing>", param(params, DESCRIPTION));
  EXPECT_EQ("<missing>", param(params, DISCOUNT));

  product.setVersion("");  // set to empty on purpose: clears the version on update
  EXPECT_EQ("", param(toParametersList(product), VERSION));
}

TEST(Converters, ProductDiscounts) {
  Product product;
  ProductDiscount first("100.00", "EUR", "10.00", String_t());
  ProductDiscount second("200.00", "EUR", String_t(), "20");
  product.addDiscount(first);
  product.addDiscount(second);
  parameters_type params = toParametersList(product);
  EXPECT_EQ(2u, count(params, DISCOUNT));

  Product cleared;
  cleared.setProductsDiscounts(std::list<ProductDiscount>());
  EXPECT_EQ("", param(toParametersList(cleared), DISCOUNT));
}

TEST(Converters, LicenseDoesNotSendReadOnlyPrice) {
  License license;
  license.setLicenseeNumber("L1");
  license.setLicenseTemplateNumber("LT1");
  license.setPrice(FixedPoint("1.00"));
  parameters_type params = toParametersList(license);
  EXPECT_EQ("L1", param(params, LICENSEE_NUMBER));
  EXPECT_EQ("LT1", param(params, LICENSE_TEMPLATE_NUMBER));
  EXPECT_EQ("<missing>", param(params, PRICE));
  EXPECT_EQ("<missing>", param(params, CURRENCY));
}

TEST(Converters, LicenseTemplateAndBundle) {
  LicenseTemplate licenseTemplate;
  licenseTemplate.setProductModuleNumber("PM1");
  licenseTemplate.setLicenseType(LicenseTypeEnum::TIMEVOLUME);
  licenseTemplate.setPrice(FixedPoint("9.99"));
  licenseTemplate.setCurrency(Currency::USD);
  parameters_type params = toParametersList(licenseTemplate);
  EXPECT_EQ("TIMEVOLUME", param(params, LICENSE_TYPE));
  EXPECT_EQ("9.99", param(params, PRICE));
  EXPECT_EQ("USD", param(params, CURRENCY));
  EXPECT_EQ("<missing>", param(params, AUTOMATIC));
  EXPECT_EQ("<missing>", param(params, HIDDEN));
  EXPECT_EQ("<missing>", param(params, HIDE_LICENSES));

  Bundle bundle;
  bundle.setName("B");
  EXPECT_EQ("<missing>", param(toParametersList(bundle), LICENSE_TEMPLATE_NUMBERS));
  EXPECT_EQ("<missing>", param(toParametersList(bundle), CURRENCY));
  bundle.addLicenseTemplateNumber("LT1");
  bundle.addLicenseTemplateNumber("LT2");
  EXPECT_EQ("LT1,LT2", param(toParametersList(bundle), LICENSE_TEMPLATE_NUMBERS));
}

TEST(Converters, TokenTransactionAndNotification) {
  Token token;
  token.setTokenType(TokenType::ACTION);
  token.addProperty(TOKEN_PROP_ACTION, TOKEN_ACTION_LICENSEE_LOGIN);
  parameters_type params = toParametersList(token);
  EXPECT_EQ("ACTION", param(params, TOKEN_TYPE));
  EXPECT_EQ("licenseeLogin", param(params, TOKEN_PROP_ACTION));
  EXPECT_EQ("<missing>", param(params, VENDOR_NUMBER));
  EXPECT_EQ("<missing>", param(params, EXPIRATION_TIME));

  Transaction transaction;
  transaction.setStatus(TransactionStatus::CLOSED);
  transaction.setSource(TransactionSource::SHOP);
  transaction.setGrandTotal(FixedPoint("10.00"));
  params = toParametersList(transaction);
  EXPECT_EQ("CLOSED", param(params, "status"));  // STATUS is also a macro of <arpa/nameser.h>
  EXPECT_EQ("10.00", param(params, GRAND_TOTAL));
  EXPECT_EQ("<missing>", param(params, DATE_CREATED));
  EXPECT_EQ("<missing>", param(params, CURRENCY));

  Notification notification;
  notification.setName("Hook");
  notification.addEvent(NOTIFICATION_EVENT_LICENSEE_CREATED);
  notification.addEvent(NOTIFICATION_EVENT_LICENSE_CREATED);
  notification.setEndpoint("https://example.com/hook");
  params = toParametersList(notification);
  EXPECT_EQ("Hook", param(params, NAME));
  EXPECT_EQ("LICENSEE_CREATED,LICENSE_CREATED", param(params, NOTIFICATION_EVENTS));
  EXPECT_EQ("WEBHOOK", param(params, NOTIFICATION_PROTOCOL));
  EXPECT_EQ("https://example.com/hook", param(params, NOTIFICATION_ENDPOINT));
  EXPECT_EQ("<missing>", param(params, NOTIFICATION_PAYLOAD));
}

TEST(RestException, MessageAndErrorId) {
  std::list<Info> details;
  details.push_back(Info("methodIsDeprecated", "WARNING", "old"));
  details.push_back(Info("NotFoundException", "ERROR", "Requested product does not exist"));
  RestException e(details, 400);
  EXPECT_EQ(400, e.http_code());
  EXPECT_EQ("NotFoundException", e.error_id());
  EXPECT_EQ(2u, e.get_details().size());
  EXPECT_STREQ("NetLicensing request failed with HTTP status 400: NotFoundException: Requested product does not exist",
               e.what());

  RestException empty(std::list<Info>(), 401);
  EXPECT_EQ("", empty.error_id());
  EXPECT_STREQ("NetLicensing request failed with HTTP status 401", empty.what());
}

TEST(ValidationParameters, Flags) {
  ValidationParameters vp;
  EXPECT_FALSE(vp.isDryRun());
  EXPECT_FALSE(vp.isForOfflineUse());
  vp.setDryRun(true);
  vp.setForOfflineUse(true);
  EXPECT_TRUE(vp.isDryRun());
  EXPECT_TRUE(vp.isForOfflineUse());
  vp.setLicenseeName("Name");
  EXPECT_EQ("Name", vp.getLicenseeName().toString());
}

// ------------------------------------------------ an update sends only what the caller set

TEST(Converters, RenamingSendsNothingElse) {
  Product product;
  product.setName("New");
  EXPECT_EQ(1u, toParametersList(product).size());

  LicenseTemplate licenseTemplate;
  licenseTemplate.setName("New");
  EXPECT_EQ(1u, toParametersList(licenseTemplate).size());

  Bundle bundle;
  bundle.setName("New");
  EXPECT_EQ(1u, toParametersList(bundle).size());

  Transaction transaction;
  transaction.setActive(false);
  parameters_type params = toParametersList(transaction);
  EXPECT_EQ(1u, params.size());
  EXPECT_EQ("false", param(params, ACTIVE));

  License license;
  license.setName("New");
  EXPECT_EQ("<missing>", param(toParametersList(license), HIDDEN));  // taken from the license template
}

TEST(Converters, ValuesThatWereSetAreSentEvenWhenFalseOrZero) {
  Product product;
  product.setLicenseeAutoCreate(false);
  product.setActive(false);
  parameters_type params = toParametersList(product);
  EXPECT_EQ("false", param(params, LICENSEE_AUTO_CREATE));
  EXPECT_EQ("false", param(params, ACTIVE));

  LicenseTemplate licenseTemplate;
  licenseTemplate.setPrice(FixedPoint("0"));
  licenseTemplate.setHidden(false);
  params = toParametersList(licenseTemplate);
  EXPECT_EQ("0", param(params, PRICE));
  EXPECT_EQ("false", param(params, HIDDEN));
}

TEST(Converters, ActiveIsTrueUntilSet) {
  BaseEntity entity;
  EXPECT_TRUE(static_cast<bool>(entity.getActive()));
  EXPECT_FALSE(entity.isActiveSet());
}

TEST(Converters, PropertiesOfTheServerAreNotSentBack) {
  Product product;
  product.addProperty(IN_USE, "true");
  product.addProperty("custom", "x");
  LicenseTemplate licenseTemplate;
  licenseTemplate.addProperty(PRODUCT_MODULE_NAME, "Module");
  parameters_type params = toParametersList(product);
  EXPECT_EQ("<missing>", param(params, IN_USE));
  EXPECT_EQ("x", param(params, "custom"));
  EXPECT_EQ("<missing>", param(toParametersList(licenseTemplate), PRODUCT_MODULE_NAME));
}

TEST(Converters, UnknownEnumValuesAreReadAsUnknownAndNeverSent) {
  EXPECT_TRUE(TransactionStatus::UNKNOWN == stringToTransactionStatus("CANCELLED"));
  EXPECT_TRUE(TransactionSource::UNKNOWN == stringToTransactionSource("SOMETHING_NEW"));
  EXPECT_TRUE(TokenType::UNKNOWN == stringToTokenType("REGISTRATION"));
  EXPECT_TRUE(LicenseTypeEnum::UNKNOWN == stringToLicenseType("NEW_TYPE"));

  Transaction transaction;
  transaction.setStatus(stringToTransactionStatus("CANCELLED"));
  transaction.setSource(stringToTransactionSource("SOMETHING_NEW"));
  parameters_type params = toParametersList(transaction);
  EXPECT_EQ("<missing>", param(params, "status"));
  EXPECT_EQ("<missing>", param(params, "source"));

  LicenseTemplate licenseTemplate;
  licenseTemplate.setLicenseType(stringToLicenseType("NEW_TYPE"));
  EXPECT_EQ("<missing>", param(toParametersList(licenseTemplate), LICENSE_TYPE));
}

}  // namespace netlicensing
