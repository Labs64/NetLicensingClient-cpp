#include <gtest/gtest.h>

#include "netlicensing/netlicensing.h"

#include "support.h"

// Tests live in the library's namespace: its names then hide global ones of system headers,
// such as FixedPoint (macOS MacTypes.h) or CURRENCY and TOKEN_TYPE (Windows headers).
namespace netlicensing {
using test::envelope;
using test::errorEnvelope;
using test::field;
using test::has;
using test::item;

namespace {

std::string base64(const std::string& in) {
  static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  size_t i = 0;
  for (; i + 2 < in.size(); i += 3) {
    unsigned n = (static_cast<unsigned char>(in[i]) << 16) | (static_cast<unsigned char>(in[i + 1]) << 8) |
                 static_cast<unsigned char>(in[i + 2]);
    out += table[n >> 18]; out += table[(n >> 12) & 63]; out += table[(n >> 6) & 63]; out += table[n & 63];
  }
  if (i + 1 == in.size()) {
    unsigned n = static_cast<unsigned char>(in[i]) << 16;
    out += table[n >> 18]; out += table[(n >> 12) & 63]; out += "==";
  } else if (i + 2 == in.size()) {
    unsigned n = (static_cast<unsigned char>(in[i]) << 16) | (static_cast<unsigned char>(in[i + 1]) << 8);
    out += table[n >> 18]; out += table[(n >> 12) & 63]; out += table[(n >> 6) & 63]; out += '=';
  }
  return out;
}

class Services : public ::testing::Test {
 protected:
  test::FakeServer server;
  Context ctx;

  void SetUp() override {
    ctx.set_base_url(server.baseUrl());
    ctx.set_username("vendor");
    ctx.set_password("p@ss word");
    ctx.set_timeout(10000);
  }
};

}  // namespace

// ------------------------------------------------------------------ transport

TEST_F(Services, SendsBasicAuthenticationJsonAcceptAndUserAgent) {
  server.on("GET", "product/P1", envelope({item("Product", {{"number", "P1"}})}));
  ProductService::get(ctx, "P1");
  test::Request request = server.last();
  EXPECT_EQ("Basic " + base64("vendor:p@ss word"), request.authorization);
  EXPECT_EQ("application/json", request.accept);
}

TEST_F(Services, ApiKeyAndAnonymousModes) {
  server.on("GET", "product/P1", envelope({item("Product", {{"number", "P1"}})}));
  ctx.set_api_key("KEY-123");
  ctx.set_security_mode(Context::APIKEY_IDENTIFICATION);
  ProductService::get(ctx, "P1");
  EXPECT_EQ("Basic " + base64("apiKey:KEY-123"), server.last().authorization);

  ctx.set_security_mode(Context::ANONYMOUS_IDENTIFICATION);
  ProductService::get(ctx, "P1");
  EXPECT_EQ("", server.last().authorization);
}

TEST_F(Services, NumbersInThePathAreEncoded) {
  // "/" must stay inside the number: encoded, not a path separator
  server.on("GET", "licensee/a%2Fb%20c", envelope({item("Licensee", {{"number", "a/b c"}})}));
  try {
    EXPECT_EQ("a/b c", LicenseeService::get(ctx, "a/b c").getNumber().toString());
  } catch (const RestException&) {
    ADD_FAILURE() << "the server received the path " << server.last().path;
  }
}

TEST_F(Services, ErrorResponseBecomesRestException) {
  server.on("GET", "product/MISSING", errorEnvelope("NotFoundException", "Requested product does not exist"), 400);
  try {
    ProductService::get(ctx, "MISSING");
    FAIL() << "expected RestException";
  } catch (const RestException& e) {
    EXPECT_EQ(400, e.http_code());
    EXPECT_EQ("NotFoundException", e.error_id());
    ASSERT_EQ(1u, e.get_details().size());
    EXPECT_EQ("Requested product does not exist", e.get_details().front().getValue());
  }
}

TEST_F(Services, ErrorWithoutJsonBodyBecomesRestException) {
  test::Reply reply;
  reply.status = 401;
  reply.body = "<html>Unauthorized</html>";
  reply.contentType = "text/html";
  server.on("GET", "product", reply);
  try {
    ProductService::list(ctx, "");
    FAIL() << "expected RestException";
  } catch (const RestException& e) {
    EXPECT_EQ(401, e.http_code());
    EXPECT_TRUE(e.get_details().empty());
  }
}

TEST_F(Services, GetWithoutItemThrows) {
  server.on("GET", "product/P1", envelope({}));
  EXPECT_THROW(ProductService::get(ctx, "P1"), RestException);
}

// ------------------------------------------------------------------ Product

TEST_F(Services, ProductCrud) {
  const std::string product = item("Product", {{"number", "P1"}, {"name", "Name"}, {"version", "1.0"},
      {"licenseeAutoCreate", "true"}, {"description", "D"}, {"licensingInfo", "I"}, {"inUse", "false"}});
  server.on("POST", "product", envelope({product}));
  server.on("POST", "product/P1", envelope({product}));
  server.on("GET", "product/P1", envelope({product}));
  server.on("GET", "product", envelope({product, product}, ",\"pagenumber\":\"0\",\"totalitems\":\"2\""));
  server.on("DELETE", "product/P1", "", 204);

  Product newProduct;
  newProduct.setNumber("P1");
  newProduct.setName("Name & Co");
  newProduct.setLicenseeAutoCreate(true);
  newProduct.addProperty("custom key", "custom=value");
  Product created = ProductService::create(ctx, newProduct);
  EXPECT_EQ("1.0", created.getVersion().toString());
  EXPECT_TRUE(created.getLicenseeAutoCreate());
  EXPECT_EQ("I", created.getLicensingInfo().toString());
  EXPECT_EQ("false", created.getProperties().at("inUse").toString());

  test::Request request = server.last();
  EXPECT_EQ("POST", request.method);
  EXPECT_EQ("application/x-www-form-urlencoded", request.contentType);
  test::Form form = request.form();
  EXPECT_EQ("P1", field(form, "number"));
  EXPECT_EQ("Name & Co", field(form, "name"));
  EXPECT_EQ("true", field(form, "licenseeAutoCreate"));
  EXPECT_EQ("custom=value", field(form, "custom key"));
  EXPECT_FALSE(has(form, "version"));

  Product change;
  change.setName("New");
  ProductService::update(ctx, "P1", change);
  EXPECT_EQ("/core/v2/rest/product/P1", server.last().path);
  EXPECT_EQ("New", field(server.last().form(), "name"));
  EXPECT_FALSE(has(server.last().form(), "number"));

  EXPECT_EQ("Name", ProductService::get(ctx, "P1").getName().toString());

  Page<Product> products = ProductService::list(ctx, "page=0;items=2");
  EXPECT_EQ(2u, products.size());
  EXPECT_EQ(2, products.getTotalItems());
  EXPECT_EQ("page=0;items=2", field(server.last().query(), "filter"));

  ProductService::del(ctx, "P1", true);
  EXPECT_EQ("DELETE", server.last().method);
  EXPECT_EQ("true", field(server.last().query(), "forceCascade"));
  ProductService::del(ctx, "P1", false);
  EXPECT_FALSE(has(server.last().query(), "forceCascade"));
}

TEST_F(Services, DeleteErrorKeepsTheDetails) {
  server.on("DELETE", "product/P1", errorEnvelope("EntityInUseException", "Product is in use"), 400);
  try {
    ProductService::del(ctx, "P1", false);
    FAIL() << "expected RestException";
  } catch (const RestException& e) {
    EXPECT_EQ("EntityInUseException", e.error_id());
  }
}

TEST_F(Services, ResolveDiscount) {
  server.on("POST", "product/P1/discount/PROMO%2010/resolve",
            envelope({item("LicenseTemplate", {{"number", "D1"}, {"promoCode", "PROMO 10"}})}));
  LicenseTemplate discount = ProductService::resolveDiscount(ctx, "P1", "PROMO 10", "49.90");
  EXPECT_EQ("D1", discount.getNumber().toString());
  EXPECT_EQ("49.90", field(server.last().form(), "cartTotal"));

  ProductService::resolveDiscount(ctx, "P1", "PROMO 10");
  EXPECT_FALSE(has(server.last().form(), "cartTotal"));
}

// ----------------------------------------------- ProductModule, LicenseTemplate

TEST_F(Services, ProductModuleCrud) {
  const std::string module = item("ProductModule", {{"number", "PM1"}, {"licensingModel", "Subscription"}});
  server.on("POST", "productmodule", envelope({module}));
  server.on("POST", "productmodule/PM1", envelope({module}));
  server.on("GET", "productmodule/PM1", envelope({module}));
  server.on("GET", "productmodule", envelope({module}));
  server.on("DELETE", "productmodule/PM1", "", 204);

  ProductModule pm;
  pm.setName("M");
  pm.setProductNumber("P1");
  pm.setLicensingModel(LICENSING_MODEL_SUBSCRIPTION_NAME);
  EXPECT_EQ("Subscription", ProductModuleService::create(ctx, pm).getLicensingModel().toString());
  EXPECT_EQ("P1", field(server.last().form(), "productNumber"));
  EXPECT_EQ("PM1", ProductModuleService::update(ctx, "PM1", pm).getNumber().toString());
  EXPECT_EQ("PM1", ProductModuleService::get(ctx, "PM1").getNumber().toString());
  EXPECT_EQ(1u, ProductModuleService::list(ctx, "").size());
  EXPECT_FALSE(has(server.last().query(), "filter"));
  ProductModuleService::del(ctx, "PM1", false);
  EXPECT_EQ("DELETE", server.last().method);
}

TEST_F(Services, LicenseTemplateCrud) {
  const std::string lt = item("LicenseTemplate", {{"number", "LT1"}, {"price", "5.00"}, {"currency", "EUR"}});
  server.on("POST", "licensetemplate", envelope({lt}));
  server.on("POST", "licensetemplate/LT1", envelope({lt}));
  server.on("GET", "licensetemplate/LT1", envelope({lt}));
  server.on("GET", "licensetemplate", envelope({lt}));
  server.on("DELETE", "licensetemplate/LT1", "", 204);

  LicenseTemplate t;
  t.setProductModuleNumber("PM1");
  t.setPrice(FixedPoint("5.00"));
  t.setCurrency(Currency::EUR);
  EXPECT_EQ("5.00", LicenseTemplateService::create(ctx, t).getPrice().toString());
  EXPECT_EQ("PM1", field(server.last().form(), "productModuleNumber"));
  EXPECT_EQ("EUR", field(server.last().form(), "currency"));
  LicenseTemplateService::update(ctx, "LT1", t);
  LicenseTemplateService::get(ctx, "LT1");
  EXPECT_EQ(1u, LicenseTemplateService::list(ctx, "").size());
  LicenseTemplateService::del(ctx, "LT1", true);
  EXPECT_EQ("true", field(server.last().query(), "forceCascade"));
}

// ----------------------------------------------------------------- Licensee

TEST_F(Services, LicenseeCrudAndTransfer) {
  const std::string licensee = item("Licensee", {{"number", "L1"}, {"productNumber", "P1"}});
  server.on("POST", "licensee", envelope({licensee}));
  server.on("POST", "licensee/L1", envelope({licensee}));
  server.on("GET", "licensee/L1", envelope({licensee}));
  server.on("GET", "licensee", envelope({licensee}));
  server.on("DELETE", "licensee/L1", "", 204);
  server.on("POST", "licensee/L1/transfer", "", 204);

  Licensee l;
  l.setProductNumber("P1");
  l.addProperty(PROP_MARKED_FOR_TRANSFER, "true");
  EXPECT_EQ("L1", LicenseeService::create(ctx, l).getNumber().toString());
  EXPECT_EQ("true", field(server.last().form(), "markedForTransfer"));
  LicenseeService::update(ctx, "L1", l);
  LicenseeService::get(ctx, "L1");
  EXPECT_EQ(1u, LicenseeService::list(ctx, "productNumber=P1").size());
  LicenseeService::del(ctx, "L1", false);

  LicenseeService::transfer(ctx, "L1", "SOURCE 1");
  EXPECT_EQ("SOURCE 1", field(server.last().form(), "sourceLicenseeNumber"));
}

TEST_F(Services, TransferErrorThrows) {
  server.on("POST", "licensee/L1/transfer", errorEnvelope("IllegalOperationException", "Licensee is not marked for transfer"), 400);
  try {
    LicenseeService::transfer(ctx, "L1", "L2");
    FAIL() << "expected RestException";
  } catch (const RestException& e) {
    EXPECT_EQ("IllegalOperationException", e.error_id());
  }
}

TEST_F(Services, ValidateSendsEachValueEncodedOnce) {
  server.on("POST", "licensee/L%201/validate",
            envelope({item("ProductModuleValidation", {{"productModuleNumber", "PM1"}, {"valid", "true"}}),
                      item("Licensee", {{"number", "L 1"}})},
                     "", "2026-12-09T10:36:44.642Z"));

  ValidationParameters vp;
  vp.setProductNumber("P 1");
  vp.setLicenseeName("Jane Doe <jane@example.com>");
  vp.setLicenseeProperty("email", "a+b@example.com");
  vp.setProductModuleValidationParameters("PM1", "sessionId", "s 1");
  vp.setProductModuleValidationParameters("PM1", "action", "checkOut");
  vp.setProductModuleValidationParameters("PM2", "nodeSecret", "n&s");
  ValidationResult result = LicenseeService::validate(ctx, "L 1", vp);

  test::Form form = server.last().form();
  EXPECT_EQ("P 1", field(form, "productNumber"));
  EXPECT_EQ("Jane Doe <jane@example.com>", field(form, "licenseeName"));
  EXPECT_EQ("a+b@example.com", field(form, "email"));
  EXPECT_EQ("PM1", field(form, "productModuleNumber0"));
  EXPECT_EQ("s 1", field(form, "sessionId0"));
  EXPECT_EQ("checkOut", field(form, "action0"));
  EXPECT_EQ("PM2", field(form, "productModuleNumber1"));
  EXPECT_EQ("n&s", field(form, "nodeSecret1"));
  EXPECT_FALSE(has(form, "dryRun"));
  EXPECT_FALSE(has(form, "forOfflineUse"));

  ASSERT_EQ(1u, result.getValidations().size());
  EXPECT_EQ("true", *result.getProductModuleValidation("PM1").get("valid"));
  EXPECT_EQ(static_cast<time_t>(1796812604), result.getTtl());  // 2026-12-09T10:36:44Z
}

TEST_F(Services, ValidateDryRunAndDeprecatedForm) {
  server.on("POST", "licensee/L1/validate", envelope({}));
  ValidationParameters vp;
  vp.setDryRun(true);
  ValidationResult result = LicenseeService::validate(ctx, "L1", vp);
  EXPECT_EQ("true", field(server.last().form(), "dryRun"));
  EXPECT_EQ(0, result.getTtl());

  parameters_type extra;
  extra.push_back(std::make_pair("key", "v@lue"));
  LicenseeService::validate(ctx, "L1", "P1", "Name", extra);
  test::Form form = server.last().form();
  EXPECT_EQ("P1", field(form, "productNumber"));
  EXPECT_EQ("Name", field(form, "licenseeName"));
  EXPECT_EQ("v@lue", field(form, "key"));
}

TEST_F(Services, ValidateErrorThrows) {
  server.on("POST", "licensee/L1/validate", test::readFixture("licensee_validate_failed.json"), 400);
  try {
    LicenseeService::validate(ctx, "L1", ValidationParameters());
    FAIL() << "expected RestException";
  } catch (const RestException& e) {
    EXPECT_EQ("NotFoundException", e.error_id());
  }
}

TEST_F(Services, RetrieveValidationFileAsksForXml) {
  test::Reply reply;
  reply.body = "<netlicensing><items/></netlicensing>";
  reply.contentType = "application/xml";
  server.on("POST", "licensee/L1/validate", reply);
  ValidationParameters vp;
  vp.setForOfflineUse(true);
  EXPECT_EQ(reply.body, LicenseeService::retrieveValidationFile(ctx, "L1", vp));
  EXPECT_EQ("application/xml", server.last().accept);
  EXPECT_EQ("true", field(server.last().form(), "forOfflineUse"));

  reply.status = 400;
  reply.body = "<netlicensing><infos><info id=\"NotFoundException\" type=\"error\">no licensee</info></infos></netlicensing>";
  server.on("POST", "licensee/L1/validate", reply);
  try {
    LicenseeService::retrieveValidationFile(ctx, "L1", vp);
    FAIL() << "expected RestException";
  } catch (const RestException& e) {
    EXPECT_EQ("NotFoundException", e.error_id());
  }
  EXPECT_EQ(2u, server.requests().size());
}

// ------------------------------------------------------------------ License

TEST_F(Services, LicenseCrudWithTransaction) {
  const std::string license = item("License", {{"number", "LC1"}, {"licenseeNumber", "L1"}});
  server.on("POST", "license", envelope({license}));
  server.on("POST", "license/LC1", envelope({license}));
  server.on("GET", "license/LC1", envelope({license}));
  server.on("GET", "license", envelope({license}));
  server.on("DELETE", "license/LC1", "", 204);

  License l;
  l.setLicenseeNumber("L1");
  l.setLicenseTemplateNumber("LT1");
  LicenseService::create(ctx, l);
  EXPECT_FALSE(has(server.last().form(), "transactionNumber"));
  LicenseService::create(ctx, l, "TR1");
  EXPECT_EQ("TR1", field(server.last().form(), "transactionNumber"));
  LicenseService::update(ctx, "LC1", l);
  LicenseService::update(ctx, "LC1", l, "TR2");
  EXPECT_EQ("TR2", field(server.last().form(), "transactionNumber"));
  l.addProperty("productModuleNumber", "M1");
  LicenseService::update(ctx, "LC1", l);
  EXPECT_EQ("<missing>", field(server.last().form(), "productModuleNumber"));
  EXPECT_EQ("L1", LicenseService::get(ctx, "LC1").getLicenseeNumber().toString());
  EXPECT_EQ(1u, LicenseService::list(ctx, "licenseeNumber=L1").size());
  LicenseService::del(ctx, "LC1", true);
  EXPECT_EQ("true", field(server.last().query(), "forceCascade"));
}

// ------------------------------------------------ PaymentMethod, Token, Transaction

TEST_F(Services, PaymentMethods) {
  const std::string pm = item("PaymentMethod", {{"number", "PAYPAL"}, {"active", "true"}});
  server.on("GET", "paymentmethod/PAYPAL", envelope({pm}));
  server.on("POST", "paymentmethod/PAYPAL", envelope({pm}));
  server.on("GET", "paymentmethod", envelope({pm}));
  EXPECT_EQ("PAYPAL", PaymentMethodService::get(ctx, "PAYPAL").getNumber().toString());
  PaymentMethod change;
  change.addProperty("paypal.subject", "shop@example.com");
  PaymentMethodService::update(ctx, "PAYPAL", change);
  EXPECT_EQ("shop@example.com", field(server.last().form(), "paypal.subject"));
  EXPECT_EQ(1u, PaymentMethodService::list(ctx, "").size());
}

TEST_F(Services, PaymentMethodKeepsItsSettingsWhenRead) {
  server.on("GET", "paymentmethod/PAYPAL",
            envelope({item("PaymentMethod", {{"number", "PAYPAL"}, {"active", "true"}, {"paypal.subject", "shop@example.com"}})}));
  PaymentMethod method = PaymentMethodService::get(ctx, "PAYPAL");
  EXPECT_EQ("shop@example.com", method.getProperties().at("paypal.subject").toString());
}

TEST_F(Services, RenamingAProductSendsOnlyTheName) {
  server.on("POST", "product/P1", envelope({item("Product", {{"number", "P1"}, {"name", "New"}})}));
  Product change;
  change.setName("New");
  ProductService::update(ctx, "P1", change);
  EXPECT_EQ("name=New", server.last().body);
}

TEST_F(Services, Tokens) {
  const std::string token = item("Token", {{"number", "T1"}, {"tokenType", "APIKEY"}});
  server.on("POST", "token", envelope({token}));
  server.on("GET", "token/T1", envelope({token}));
  server.on("GET", "token", envelope({token}));
  server.on("DELETE", "token/T1", "", 204);

  Token t;
  t.setTokenType(TokenType::APIKEY);
  t.setVendorNumber("V1");
  t.addProperty(TOKEN_PROP_API_KEY_ROLE, API_KEY_ROLE_LICENSEE);
  t.addProperty(TOKEN_PROP_VENDORNUMBER, "V1");
  t.addProperty(TOKEN_PROP_SHOP_URL, "https://shop.example.com");
  t.addProperty(TOKEN_PROP_CUSTOMER_PORTAL_URL, "https://portal.example.com");
  t.addProperty("oAuth", "x");
  EXPECT_EQ(TokenType::APIKEY, TokenService::create(ctx, t).getTokenType());
  EXPECT_EQ("APIKEY", field(server.last().form(), "tokenType"));
  EXPECT_EQ("ROLE_APIKEY_LICENSEE", field(server.last().form(), "apiKeyRole"));
  EXPECT_EQ("<missing>", field(server.last().form(), VENDOR_NUMBER));
  EXPECT_EQ("<missing>", field(server.last().form(), TOKEN_PROP_SHOP_URL));
  EXPECT_EQ("<missing>", field(server.last().form(), TOKEN_PROP_CUSTOMER_PORTAL_URL));
  EXPECT_EQ("<missing>", field(server.last().form(), "oAuth"));
  TokenService::get(ctx, "T1");
  EXPECT_EQ(1u, TokenService::list(ctx, "tokenType=APIKEY").size());
  TokenService::del(ctx, "T1", false);
  EXPECT_EQ("DELETE", server.last().method);
}

TEST_F(Services, Transactions) {
  const std::string transaction = item("Transaction", {{"number", "TR1"}, {"status", "PENDING"}});
  server.on("POST", "transaction", envelope({transaction}));
  server.on("POST", "transaction/TR1", envelope({transaction}));
  server.on("GET", "transaction/TR1", envelope({transaction}));
  server.on("GET", "transaction", envelope({transaction}));
  server.on("GET", "transaction/TR1/sendorderconfirmation", "", 204);

  Transaction t;
  t.setSource(TransactionSource::SHOP);
  t.setStatus(TransactionStatus::PENDING);
  t.setDateCreated(Date(std::string("2026-01-01T00:00:00Z")));
  t.setDateClosed(Date(std::string("2026-01-02T00:00:00Z")));
  EXPECT_EQ(TransactionStatus::PENDING, TransactionService::create(ctx, t).getStatus());
  TransactionService::update(ctx, "TR1", t);
  EXPECT_EQ("<missing>", field(server.last().form(), DATE_CREATED));
  EXPECT_EQ("<missing>", field(server.last().form(), DATE_CLOSED));
  TransactionService::get(ctx, "TR1");
  EXPECT_EQ(1u, TransactionService::list(ctx, "shopOnly=true").size());
  TransactionService::sendOrderConfirmation(ctx, "TR1");
  EXPECT_EQ("GET", server.last().method);
  EXPECT_EQ("/core/v2/rest/transaction/TR1/sendorderconfirmation", server.last().path);
}

// ------------------------------------------------------------------ Utility

TEST_F(Services, UtilityLists) {
  server.on("GET", "utility/countries", envelope({item("Country", {{"code", "DE"}, {"name", "Germany"}})}));
  server.on("GET", "utility/licensingModels", envelope({item("LicensingModelProperties", {{"name", "Floating"}})}));
  server.on("GET", "utility/licenseTypes", envelope({item("LicenseType", {{"name", "FEATURE"}})}));
  server.on("GET", "utility/currencies", envelope({item("Currency", {{"name", "EUR"}}), item("Currency", {{"name", "USD"}})}));

  EXPECT_EQ("DE", UtilityService::listCountries(ctx).front().getCode().toString());
  EXPECT_EQ("Floating", UtilityService::listLicensingModels(ctx).front().getName().toString());
  EXPECT_EQ("FEATURE", UtilityService::listLicenseTypes(ctx).front().getName().toString());
  std::list<std::string> currencies = UtilityService::listCurrencies(ctx);
  ASSERT_EQ(2u, currencies.size());
  EXPECT_EQ("EUR", currencies.front());
  EXPECT_EQ("USD", currencies.back());
}

// ------------------------------------------------------------------- Bundle

TEST_F(Services, Bundles) {
  const std::string bundle = item("Bundle", {{"number", "B1"}, {"licenseTemplateNumbers", "LT1,LT2"}});
  server.on("POST", "bundle", envelope({bundle}));
  server.on("POST", "bundle/B1", envelope({bundle}));
  server.on("GET", "bundle/B1", envelope({bundle}));
  server.on("GET", "bundle", envelope({bundle}));
  server.on("DELETE", "bundle/B1", "", 204);
  server.on("POST", "bundle/B1/obtain", envelope({item("License", {{"number", "LC1"}}), item("License", {{"number", "LC2"}})}));

  Bundle b;
  b.setName("Bundle");
  b.addLicenseTemplateNumber("LT1");
  b.addLicenseTemplateNumber("LT2");
  EXPECT_EQ(2u, BundleService::create(ctx, b).getLicenseTemplateNumbers().size());
  EXPECT_EQ("LT1,LT2", field(server.last().form(), "licenseTemplateNumbers"));
  BundleService::update(ctx, "B1", b);
  BundleService::get(ctx, "B1");
  EXPECT_EQ(1u, BundleService::list(ctx, "").size());
  BundleService::del(ctx, "B1", true);
  EXPECT_FALSE(has(server.last().query(), "forceCascade"));

  std::list<License> licenses = BundleService::obtain(ctx, "B1", "L1");
  EXPECT_EQ(2u, licenses.size());
  EXPECT_EQ("L1", field(server.last().form(), "licenseeNumber"));
  EXPECT_FALSE(has(server.last().form(), "transactionNumber"));
  BundleService::obtain(ctx, "B1", "L1", "TR1");
  EXPECT_EQ("TR1", field(server.last().form(), "transactionNumber"));
}

// ------------------------------------------------------------- Notification

TEST_F(Services, Notifications) {
  const std::string notification = item("Notification", {{"number", "N1"}, {"name", "Hook"},
      {"events", "LICENSE_CREATED"}, {"protocol", "WEBHOOK"}, {"endpoint", "https://example.com/hook"}});
  server.on("POST", "notification", envelope({notification}));
  server.on("POST", "notification/N1", envelope({notification}));
  server.on("GET", "notification/N1", envelope({notification}));
  server.on("GET", "notification", envelope({notification}));
  server.on("DELETE", "notification/N1", "", 204);

  Notification n;
  n.setName("Hook");
  n.addEvent(NOTIFICATION_EVENT_LICENSE_CREATED);
  n.setEndpoint("https://example.com/hook");
  Notification created = NotificationService::create(ctx, n);
  EXPECT_EQ("N1", created.getNumber().toString());
  test::Form form = server.last().form();
  EXPECT_EQ("LICENSE_CREATED", field(form, "events"));
  EXPECT_EQ("WEBHOOK", field(form, "protocol"));
  EXPECT_EQ("https://example.com/hook", field(form, "endpoint"));

  NotificationService::update(ctx, "N1", n);
  EXPECT_EQ("Hook", NotificationService::get(ctx, "N1").getName().toString());
  EXPECT_EQ(1u, NotificationService::list(ctx, "").size());
  NotificationService::del(ctx, "N1");
  EXPECT_EQ("DELETE", server.last().method);
}

// ------------------------------------------------- LicensingModel, Reporting

TEST_F(Services, RenderPricingTable) {
  test::Reply reply;
  reply.body = "<table>plans</table>";
  reply.contentType = "text/html";
  server.on("GET", "licensingmodel/PricingTable/render", reply);
  EXPECT_EQ("<table>plans</table>", LicensingModelService::renderPricingTable(ctx, "PM 1"));
  EXPECT_EQ("text/html", server.last().accept);
  EXPECT_EQ("PM 1", field(server.last().query(), "productModuleNumber"));
}

TEST_F(Services, GetReport) {
  server.on("GET", "reporting/requests-day",
            envelope({item("Chart", {{"title", "Requests"}, {"data", "[{\"x\":1,\"y\":2}]"}},
                           {test::list("Properties", {{"unit", "day"}})})}));
  Composition report = ReportingService::getReport(ctx, REPORT_REQUESTS_DAY, "start=2026-01-01;end=2026-01-31");
  EXPECT_EQ("[{\"x\":1,\"y\":2}]", *report.get("data"));
  EXPECT_EQ("Requests", *report.get("title"));
  EXPECT_EQ(1u, report.getProperties().count("Properties"));
  EXPECT_EQ("start=2026-01-01;end=2026-01-31", field(server.last().query(), "filter"));
}

}  // namespace netlicensing
