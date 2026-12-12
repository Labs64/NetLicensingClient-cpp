// Walks through the NetLicensing services with the public demo account (demo/demo).
// Set NETLICENSING_USERNAME, NETLICENSING_PASSWORD and NETLICENSING_BASE_URL to use another account.
// Everything the demo creates is deleted at the end.

#include <chrono>
#include <thread>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>

#include "netlicensing/netlicensing.h"

// A 403 without a NetLicensing message is taken to come from the gateway in front of NetLicensing, which
// throttles frequent writes to the shared demo account. The assumption, not verified, is that the gateway
// rejects such a request before NetLicensing handles it, so that repeating it duplicates nothing.
// A permission error carries a message and is not retried. The waits add up to eleven and a half minutes.
template <typename Call>
auto retryThrottled(Call call) -> decltype(call()) {
  const int waits[] = {30, 60, 120, 240, 240};
  for (size_t attempt = 0;; ++attempt) {
    try {
      return call();
    } catch (const netlicensing::RestException& e) {
      if (e.http_code() != 403 || !e.get_details().empty() || attempt >= 5) throw;
      std::cout << "Throttled by the gateway, retrying in " << waits[attempt] << " s" << std::endl;
      std::this_thread::sleep_for(std::chrono::seconds(waits[attempt]));
    }
  }
}

static std::string setting(const char* name, const char* fallback) {
  const char* value = std::getenv(name);
  return (value && *value) ? value : fallback;
}

// Everything the demo creates and has not deleted yet. Numbers are recorded before the next call can fail.
struct Created {
  std::string productNumber;
  std::string apiKeyNumber;
  std::string shopTokenNumber;
  std::string bundleShopTokenNumber;
  std::string bundleNumber;
};

static bool deleteToken(netlicensing::Context& ctx, std::string& number) {
  if (number.empty()) return true;
  try {
    retryThrottled([&] { return netlicensing::TokenService::del(ctx, number, false); });
    number.clear();
    return true;
  } catch (const std::runtime_error& err) {
    std::cerr << "Could not delete token " << number << ": " << err.what() << std::endl;
    return false;
  }
}

// Deletes what is left. Returns false if something could not be deleted.
static bool cleanUp(netlicensing::Context& ctx, Created& created) {
  ctx.set_security_mode(netlicensing::Context::BASIC_AUTHENTICATION);
  bool ok = true;
  ok = deleteToken(ctx, created.bundleShopTokenNumber) && ok;
  ok = deleteToken(ctx, created.shopTokenNumber) && ok;
  ok = deleteToken(ctx, created.apiKeyNumber) && ok;
  try {
    if (!created.bundleNumber.empty()) {
      retryThrottled([&] { return netlicensing::BundleService::del(ctx, created.bundleNumber, true); });
      created.bundleNumber.clear();
    }
  } catch (const std::runtime_error& err) {
    std::cerr << "Could not delete bundle " << created.bundleNumber << ": " << err.what() << std::endl;
    ok = false;
  }
  try {
    if (!created.productNumber.empty()) {
      retryThrottled([&] { return netlicensing::ProductService::del(ctx, created.productNumber, true); });
      created.productNumber.clear();
    }
  } catch (const std::runtime_error& err) {
    std::cerr << "Could not delete product " << created.productNumber << ": " << err.what() << std::endl;
    ok = false;
  }
  return ok;
}

int main(int argc, char* argv[]) {
  using namespace netlicensing;

  //generate random number
  std::random_device seed;
  std::mt19937 gen(seed());
  std::stringstream ss;
  ss << gen();
  std::string randomNumber = ss.str();

  std::string productNumber = "P"+randomNumber;
  std::string productModuleNumber = "PM"+randomNumber;
  std::string licenseTemplateNumber = "LT"+randomNumber;
  std::string licenseeNumber = "L"+randomNumber;
  std::string licenseNumber = "LC"+randomNumber;
  std::string licenseeName = "Licensee "+randomNumber;
  std::string bundleNumber = "B"+randomNumber;
  std::string bundleName = "Bundle "+randomNumber;

  std::cout << "Hello, this is NetLicensing demo client\n";
  std::cout << "Product endpoint " << endpoint<Product>() << std::endl;
  std::cout << "Product test number " << productNumber << std::endl;

  Context ctx;
  ctx.set_base_url(setting("NETLICENSING_BASE_URL", "https://go.netlicensing.io/core/v2/rest/"));
  ctx.set_username(setting("NETLICENSING_USERNAME", "demo"));
  ctx.set_password(setting("NETLICENSING_PASSWORD", "demo"));

  Created created;

  try {

    // region ********* Lists

    std::list<LicenseType> licenseTypes = retryThrottled([&] { return UtilityService::listLicenseTypes(ctx); });
    if (licenseTypes.size()) {
      std::cout << "License Types:" << std::endl;
      for (auto const& i : licenseTypes) {
        std::cout << i.toString() << std::endl;
      }
    }

    std::list<LicensingModel> licensingModels = retryThrottled([&] { return UtilityService::listLicensingModels(ctx); });
    if (licensingModels.size()) {
      std::cout << "LicensingModel:" << std::endl;
      for (auto const& i : licensingModels) {
        std::cout << i.toString() << std::endl;
      }
    }

    // endregion

    // region ********* Product

    Product newProduct;
    newProduct.setName("Demo product");
    newProduct.setNumber(productNumber);
    newProduct.addProperty("CustomKey", "CustomValue");
    Product product = retryThrottled([&] { return ProductService::create(ctx, newProduct); });
    created.productNumber = productNumber;
    std::cout << "Added product: " << product.getName().toString() << std::endl;

    std::string productString(product.toString());

    product = retryThrottled([&] { return ProductService::get(ctx, productNumber); });
    std::cout << "Got product: " << productString << std::endl;

    Page<Product> products = retryThrottled([&] { return ProductService::list(ctx, "page=0;items=10"); });
    std::cout << "Products: page " << products.getPageNumber() << " of " << products.getTotalPages()
              << ", " << products.getTotalItems() << " in all" << std::endl;
    if (products.size()) {
      std::cout << "Got the following products:" << std::endl;
      for (auto const& i : products) {
        std::cout << i.toString() << std::endl;
      }
    }

    newProduct.setName("Updated name");
    newProduct = retryThrottled([&] { return ProductService::update(ctx, newProduct.getNumber(), newProduct); });
    productString = newProduct.toString();
    std::cout << "Updated product: " << productString << std::endl;

    product = retryThrottled([&] { return ProductService::get(ctx, productNumber); });

    retryThrottled([&] { return ProductService::del(ctx, product.getNumber(), false); });
    std::cout << "Deleted Product!" << std::endl;

    products = retryThrottled([&] { return ProductService::list(ctx, ""); });
    if (products.size()) {
      std::cout << "Got the following products:" << std::endl;
      for (auto const& i : products) {
        std::cout << i.toString() << std::endl;
      }
    }

    newProduct.setName("New Product");
    product = retryThrottled([&] { return ProductService::create(ctx, newProduct); });
    productString = product.toString();
    std::cout << "Added product again: " << productString << std::endl;

    products = retryThrottled([&] { return ProductService::list(ctx, ""); });
    if (products.size()) {
      std::cout << "Got the following products:" << std::endl;
      for (auto const& i : products) {
        std::cout << i.toString() << std::endl;
      }
    }

    // endregion

    // region ********* Product Module

    ProductModule newProductModule;
    newProductModule.setNumber(productModuleNumber);
    newProductModule.setName("Demo product module");
    newProductModule.setLicensingModel(LICENSING_MODEL_TRY_AND_BUY_NAME);
    newProductModule.setProductNumber(productNumber);
    newProductModule.addProperty("CustomKey", "CustomValue");

    ProductModule productModule = retryThrottled([&] { return ProductModuleService::create(ctx, newProductModule); });
    std::cout << "Added product module: " << productModule.getName().toString() << std::endl;

    productModule = retryThrottled([&] { return ProductModuleService::get(ctx, productModuleNumber); });
    std::string productModuleString(productModule.toString());
    std::cout << "Got product module: " << productModuleString << std::endl;

    std::list<ProductModule> productModules = retryThrottled([&] { return ProductModuleService::list(ctx, ""); });
    if (productModules.size()) {
      std::cout << "Got the following product modules: " << std::endl;
      for (auto const& i : productModules) {
        std::cout << i.toString() << std::endl;
      }
    }

    newProductModule.setName("Updated name");
    newProductModule = retryThrottled([&] { return ProductModuleService::update(ctx, newProductModule.getNumber(), newProductModule); });
    productModuleString = newProductModule.toString();
    std::cout << "Updated product module: " << productModuleString << std::endl;

    retryThrottled([&] { return ProductModuleService::del(ctx, newProductModule.getNumber(), false); });
    std::cout << "Deleted Product Module!" << std::endl;

    productModules = retryThrottled([&] { return ProductModuleService::list(ctx, ""); });
    if (productModules.size()) {
      std::cout << "Got the following product modules: " << std::endl;
      for (auto const& i : productModules) {
        std::cout << i.toString() << std::endl;
      }
    }

    newProductModule.setName("Demo product module");
    productModule = retryThrottled([&] { return ProductModuleService::create(ctx, newProductModule); });
    std::cout << "Added product module again: " << productModule.getName().toString() << std::endl;

    productModules = retryThrottled([&] { return ProductModuleService::list(ctx, ""); });
    if (productModules.size()) {
      std::cout << "Got the following product modules: " << std::endl;
      for (auto const& i : productModules) {
        std::cout << i.toString() << std::endl;
      }
    }

    // endregion

    // region ********* LicenseTemplate

    LicenseTemplate newLicenseTemplate;
    newLicenseTemplate.setNumber(licenseTemplateNumber);
    newLicenseTemplate.setName("Demo Evaluation Period");
    newLicenseTemplate.setLicenseType(LicenseTypeEnum::FEATURE);
    newLicenseTemplate.setPrice(FixedPoint("12.50"));
    newLicenseTemplate.setCurrency(Currency::EUR);
    newLicenseTemplate.setAutomatic(false);
    newLicenseTemplate.setHidden(false);
    newLicenseTemplate.setProductModuleNumber(productModuleNumber);
    newLicenseTemplate.addProperty("CustomKey", "CustomValue");
    LicenseTemplate licenseTemplate = retryThrottled([&] { return LicenseTemplateService::create(ctx, newLicenseTemplate); });
    std::cout << "Added license template: " << licenseTemplate.getName().toString() << std::endl;

    licenseTemplate = retryThrottled([&] { return LicenseTemplateService::get(ctx, licenseTemplateNumber); });
    std::string licenseTemplateString(licenseTemplate.toString());
    std::cout << "Got license template: " << licenseTemplateString << std::endl;

    std::list<LicenseTemplate> licenseTemplates = retryThrottled([&] { return LicenseTemplateService::list(ctx, ""); });
    if (licenseTemplates.size()) {
      std::cout << "Got the following license templates: " << std::endl;
      for (auto const& i : licenseTemplates) {
        std::cout << i.toString() << std::endl;
      }
    }

    newLicenseTemplate.setName("Updated name");
    newLicenseTemplate = retryThrottled([&] { return LicenseTemplateService::update(ctx, newLicenseTemplate.getNumber(), newLicenseTemplate); });
    licenseTemplateString = newLicenseTemplate.toString();
    std::cout << "Updated license template: " << licenseTemplateString << std::endl;

    retryThrottled([&] { return LicenseTemplateService::del(ctx, newLicenseTemplate.getNumber(), true); });
    std::cout << "Deleted license template!" << std::endl;

    licenseTemplates = retryThrottled([&] { return LicenseTemplateService::list(ctx, ""); });
    if (licenseTemplates.size()) {
      std::cout << "Got the following license templates: " << std::endl;
      for (auto const& i : licenseTemplates) {
        std::cout << i.toString() << std::endl;
      }
    }

    newLicenseTemplate.setName("Demo Evaluation Period");
    licenseTemplate = retryThrottled([&] { return LicenseTemplateService::create(ctx, newLicenseTemplate); });
    std::cout << "Added license template again: " << licenseTemplate.getName().toString() << std::endl;

    licenseTemplates = retryThrottled([&] { return LicenseTemplateService::list(ctx, ""); });
    if (licenseTemplates.size()) {
      std::cout << "Got the following license templates: " << std::endl;
      for (auto const& i : licenseTemplates) {
        std::cout << i.toString() << std::endl;
      }
    }

    // endregion

    // region ********* Licensee

    Licensee newLicensee;
    newLicensee.setName("Demo licensee");
    newLicensee.setNumber(licenseeNumber);
    newLicensee.setProductNumber(productNumber);
    newLicensee.addProperty("CustomKey", "CustomValue");
    Licensee licensee = retryThrottled([&] { return LicenseeService::create(ctx, newLicensee); });
    std::cout << "Added licensee: " << licensee.getName().toString() << std::endl;

    std::string licenseeString(licensee.toString());

    std::list<Licensee> licensees = retryThrottled([&] { return LicenseeService::list(ctx, ""); });
    if (licensees.size()) {
      std::cout << "Got the following licensees:" << std::endl;
      for (auto const& i : licensees) {
        std::cout << i.toString() << std::endl;
      }
    }

    retryThrottled([&] { return LicenseeService::del(ctx, licenseeNumber, true); });
    std::cout << "Deleted licensee!" << std::endl;

    licensees = retryThrottled([&] { return LicenseeService::list(ctx, ""); });
    if (licensees.size()) {
      std::cout << "Got the following licensees after delete: " << std::endl;
      for (auto const& i : licensees) {
        std::cout << i.toString() << std::endl;
      }
    }

    licensee = retryThrottled([&] { return LicenseeService::create(ctx, newLicensee); });
    std::cout << "Added licensee again: " << licensee.getName().toString() << std::endl;

    licensee = retryThrottled([&] { return LicenseeService::get(ctx, licenseeNumber); });
    licenseeString = licensee.toString();
    std::cout << "Got licensee: " << licenseeString << std::endl;

    // endregion

    // region ********* License

    License newLicense;
    newLicense.setName("Demo license");
    newLicense.setNumber(licenseNumber);
    newLicense.setLicenseTemplateNumber(licenseTemplateNumber);
    newLicense.setLicenseeNumber(licenseeNumber);
    newLicense.addProperty("CustomKey", "CustomValue");
    License license = retryThrottled([&] { return LicenseService::create(ctx, newLicense); });
    std::cout << "Added license: " << license.getName().toString() << std::endl;

    std::string licenseString(license.toString());

    std::list<License> licenses = retryThrottled([&] { return LicenseService::list(ctx, ""); });
    if (licenses.size()) {
      std::cout << "Got the following licenses:" << std::endl;
      for (auto const& i : licenses) {
        std::cout << i.toString() << std::endl;
      }
    }

    retryThrottled([&] { return LicenseService::del(ctx, licenseNumber, true); });
    std::cout << "Deleted license!" << std::endl;

    licenses = retryThrottled([&] { return LicenseService::list(ctx, ""); });
    if (licenses.size()) {
      std::cout << "Got the following licenses: " << std::endl;
      for (auto const& i : licenses) {
        std::cout << i.toString() << std::endl;
      }
    }

    license = retryThrottled([&] { return LicenseService::create(ctx, newLicense); });
    std::cout << "Added license again: " << license.getName().toString() << std::endl;

    license = retryThrottled([&] { return LicenseService::get(ctx, licenseNumber); });
    licenseString = license.toString();
    std::cout << "Got license: " << licenseString << std::endl;

    // endregion

    // region ********* PaymentMethod

    std::list<PaymentMethod> paymentMethods = retryThrottled([&] { return PaymentMethodService::list(ctx, ""); });
    if (paymentMethods.size()) {
      std::cout << "Got the payment methods:" << std::endl;
      for (auto const& i : paymentMethods) {
        std::cout << i.toString() << std::endl;
      }
    }

    // endregion

    // region ********* Token

    Token newToken;
    newToken.setTokenType(TokenType::APIKEY);
    Token apiKey = retryThrottled([&] { return TokenService::create(ctx, newToken); });
    created.apiKeyNumber = apiKey.getNumber().toString();
    std::cout << "Created APIKey: " << created.apiKeyNumber << std::endl;

    newToken.setTokenType(TokenType::SHOP);
    newToken.addProperty(LICENSEE_NUMBER, licenseeNumber);
    ctx.set_security_mode(netlicensing::Context::APIKEY_IDENTIFICATION);
    ctx.set_api_key(apiKey.getNumber().toString());
    Token shopToken = retryThrottled([&] { return TokenService::create(ctx, newToken); });
    ctx.set_security_mode(netlicensing::Context::BASIC_AUTHENTICATION);
    created.shopTokenNumber = shopToken.getNumber().toString();
    std::string tokenString(shopToken.toString());
    std::cout << "Got the following shop token: " << tokenString << std::endl;

    std::list<Token> tokens = retryThrottled([&] { return TokenService::list(ctx, std::string(TOKEN_TYPE)+"="+tokenTypeToString(TokenType::SHOP)); });
    if (tokens.size()) {
      std::cout << "Got the following shop tokens: " << std::endl;
      for (auto const& i : tokens) {
        std::cout << i.toString() << std::endl;
      }
    }

    retryThrottled([&] { return TokenService::del(ctx, shopToken.getNumber(), true); });
    created.shopTokenNumber.clear();
    std::cout << "Deleted shop token!" << std::endl;

    tokens = retryThrottled([&] { return TokenService::list(ctx, std::string(TOKEN_TYPE)+"="+tokenTypeToString(TokenType::SHOP)); });
    if (tokens.size()) {
      std::cout << "Got the following shop tokens after delete: " << std::endl;
      for (auto const& i : tokens) {
        std::cout << i.toString() << std::endl;
      }
    }

    // endregion

    // region ********* Validate

    ValidationParameters vParams = ValidationParameters();
    vParams.setProductModuleValidationParameters(productModuleNumber, "paramKey", "paramValue");
    vParams.setLicenseeName(licenseeName);
    vParams.setProductNumber(productNumber);
    vParams.setLicenseeProperty("some-licensee-property-key","some-licensee-property-value");
    ValidationResult vres = retryThrottled([&] { return LicenseeService::validate(ctx, licenseeNumber, vParams); });
    std::cout << "Validation result for created licensee:\n" << vres.toString() << std::endl;

    vParams.setDryRun(true);
    vres = retryThrottled([&] { return LicenseeService::validate(ctx, licenseeNumber, vParams); });
    std::cout << "Dry run validation result:\n" << vres.toString() << std::endl;

    // endregion

    // region ********* Transfer
    Licensee transferLicensee;
    transferLicensee.setNumber("TR" + licenseeNumber);
    transferLicensee.setProductNumber(productNumber);
    transferLicensee.addProperty(PROP_MARKED_FOR_TRANSFER, "true");
    transferLicensee = retryThrottled([&] { return LicenseeService::create(ctx, transferLicensee); });
    std::cout << "Added transfer licensee: " << transferLicensee.getNumber().toString() << std::endl;

    License transferLicense;
    transferLicense.setNumber("LTR" + licenseNumber);
    transferLicense.setLicenseTemplateNumber(licenseTemplateNumber);
    transferLicense.setLicenseeNumber(transferLicensee.getNumber());
    License newTransferLicense = retryThrottled([&] { return LicenseService::create(ctx, transferLicense); });
    std::cout << "Added license for transfer: " << transferLicense.getNumber().toString() << std::endl;

    retryThrottled([&] { return LicenseeService::transfer(ctx, licensee.getNumber(), transferLicensee.getNumber()); });

    licenses = retryThrottled([&] { return LicenseService::list(ctx, std::string(LICENSEE_NUMBER)+"="+licensee.getNumber().toString()); });
    if (licenses.size()) {
      std::cout << "Got the following licenses after transfer:" << std::endl;
      for (auto const& i : licenses) {
        std::cout << i.toString() << std::endl;
      }
    }

    Licensee transferLicenseeWithApiKey;
    transferLicenseeWithApiKey.setNumber("Key" + licenseeNumber);
    transferLicenseeWithApiKey.setProductNumber(productNumber);
    transferLicenseeWithApiKey.addProperty(PROP_MARKED_FOR_TRANSFER, "true");
    transferLicenseeWithApiKey = retryThrottled([&] { return LicenseeService::create(ctx, transferLicenseeWithApiKey); });
    std::cout << "Added licensee for transfer: " << transferLicenseeWithApiKey.getNumber().toString() << std::endl;

    License transferLicenseWithApiKey;
    transferLicenseWithApiKey.setNumber("Key" + licenseNumber);
    transferLicenseWithApiKey.setLicenseTemplateNumber(licenseTemplateNumber);
    transferLicenseWithApiKey.setLicenseeNumber(transferLicenseeWithApiKey.getNumber());
    retryThrottled([&] { return LicenseService::create(ctx, transferLicenseWithApiKey); });

    ctx.set_security_mode(netlicensing::Context::APIKEY_IDENTIFICATION);
    retryThrottled([&] { return LicenseeService::transfer(ctx, licensee.getNumber(), transferLicenseeWithApiKey.getNumber()); });
    ctx.set_security_mode(netlicensing::Context::BASIC_AUTHENTICATION);

    licenses = retryThrottled([&] { return LicenseService::list(ctx, std::string(LICENSEE_NUMBER)+"="+licensee.getNumber().toString()); });
    if (licenses.size()) {
      std::cout << "Got the following licenses after transfer: " << std::endl;
      for (auto const& i : licenses) {
        std::cout << i.toString() << std::endl;
      }
    }

    // endregion

    // region ********* Transactions
    std::list<Transaction> transactions = retryThrottled([&] { return TransactionService::list(ctx, std::string(SOURCE_SHOP_ONLY)+"=true"); });
    if (transactions.size()) {
      std::cout << "Got the following transactions shop only: " << std::endl;
      for (auto const& i : transactions) {
        std::cout << i.toString() << std::endl;
      }
    }

    transactions = retryThrottled([&] { return TransactionService::list(ctx, ""); });
    if (transactions.size()) {
      std::cout << "Got the following transactions after transfer: " << std::endl;
      for (auto const& i : transactions) {
        std::cout << i.toString() << std::endl;
      }
    }

    // endregion

    // region ********* Bundle
    std::list<String_t> licenseTemplateNumbers;
    licenseTemplateNumbers.push_back(licenseTemplateNumber);

    Bundle newBundle;
    newBundle.setNumber(bundleNumber);
    newBundle.setName(bundleName);
    newBundle.setDescription("Demo bundle");
    newBundle.setLicenseTemplateNumbers(licenseTemplateNumbers);
    newBundle.setPrice(FixedPoint("12.50"));
    newBundle.setCurrency(Currency::EUR);
    newBundle.addProperty("CustomKey", "CustomValue");

    Bundle bundle = retryThrottled([&] { return BundleService::create(ctx, newBundle); });
    created.bundleNumber = bundleNumber;
    std::cout << "Added bundle: " << bundle.getName().toString() << std::endl;

    bundle = retryThrottled([&] { return BundleService::get(ctx, bundleNumber); });
    std::string bundleString(bundle.toString());
    std::cout << "Got bundle: " << bundleString << std::endl;

    std::list<Bundle> bundles = retryThrottled([&] { return BundleService::list(ctx, ""); });
    if (bundles.size()) {
        std::cout << "Got the following bundles: " << std::endl;
        for (auto const& i : bundles) {
            std::cout << i.toString() << std::endl;
        }
    }

    std::string bProductModuleNumber = "BP" + randomNumber;
    ProductModule bProductModule;
    bProductModule.setNumber(bProductModuleNumber);
    bProductModule.setName("Demo product module");
    bProductModule.setLicensingModel(LICENSING_MODEL_SUBSCRIPTION_NAME);
    bProductModule.setProductNumber(productNumber);

    std::string bLicenseTemplateNumber = "BLT" + randomNumber;
    LicenseTemplate bLicenseTemplate;
    bLicenseTemplate.setNumber(bLicenseTemplateNumber);
    bLicenseTemplate.setName("Template for Bundle");
    bLicenseTemplate.setLicenseType(LicenseTypeEnum::TIMEVOLUME);
    bLicenseTemplate.addProperty("timeVolume", "3");
    bLicenseTemplate.setPrice(FixedPoint("5.00"));
    bLicenseTemplate.setCurrency(Currency::EUR);
    bLicenseTemplate.setAutomatic(false);
    bLicenseTemplate.setHidden(false);
    bLicenseTemplate.setProductModuleNumber(bProductModuleNumber);

    bProductModule = retryThrottled([&] { return ProductModuleService::create(ctx, bProductModule); });
    bLicenseTemplate = retryThrottled([&] { return LicenseTemplateService::create(ctx, bLicenseTemplate); });

    bundle.addLicenseTemplateNumber(bLicenseTemplateNumber);

    bundle.setName("Updated name");
    bundle = retryThrottled([&] { return BundleService::update(ctx, bundleNumber, bundle); });
    bundleString = bundle.toString();
    std::cout << "Updated bundle: " << bundleString << std::endl;

    std::list<License> obtainedLicenses = retryThrottled([&] { return BundleService::obtain(ctx, bundleNumber, licenseeNumber, ""); });
    std::cout << "Obtained licenses: " << std::endl;
    for (auto const& i : obtainedLicenses) {
        std::cout << i.toString() << std::endl;
    }

    // bundle shop token
    Token bundleShopToken;
    bundleShopToken.setTokenType(TokenType::SHOP);
    bundleShopToken.addProperty(LICENSEE_NUMBER, licenseeNumber);
    bundleShopToken.addProperty(BUNDLE_NUMBER, bundleNumber);

    bundleShopToken = retryThrottled([&] { return TokenService::create(ctx, bundleShopToken); });
    created.bundleShopTokenNumber = bundleShopToken.getNumber().toString();
    std::string bundleShopTokenString = bundleShopToken.toString();
    std::cout << "Bundle shop token: " << bundleShopTokenString << std::endl;

    // cleanup
    retryThrottled([&] { return LicenseTemplateService::del(ctx, bLicenseTemplateNumber, true); });
    retryThrottled([&] { return ProductModuleService::del(ctx, bProductModuleNumber, true); });
    retryThrottled([&] { return BundleService::del(ctx, bundleNumber, true); });
    created.bundleNumber.clear();
    std::cout << "Deleted bundle!" << std::endl;
    
    // endregion

    // region ********* Utility

    std::list<std::string> currencies = retryThrottled([&] { return UtilityService::listCurrencies(ctx); });
    std::cout << "Currencies:";
    for (const std::string& currency : currencies) {
      std::cout << " " << currency;
    }
    std::cout << std::endl;

    // endregion

    std::cout << "All done." << std::endl;

    if (!cleanUp(ctx, created)) {
      std::cerr << "Clean up failed: the demo account still holds entities of this run." << std::endl;
      return 3;
    }
    std::cout << "Clean up!" << std::endl;
  }
  catch (const RestException& e) {
    std::cerr << e.what() << " code " << e.http_code() << std::endl;
    for (auto det : e.get_details()) {
      std::cerr << det.to_string() << std::endl;
    }

    cleanUp(ctx, created);
    return 2;
  }
  catch (const std::runtime_error& err) {
    std::cerr << err.what() << std::endl;

    cleanUp(ctx, created);
    return 1;
  }

  return 0;
}
