#include <gtest/gtest.h>

#include "netlicensing/mapper.h"
#include "netlicensing/service.h"
#include "netlicensing/traversal.h"

#include "support.h"

// Tests live in the library's namespace: its names then hide global ones of system headers,
// such as FixedPoint (macOS MacTypes.h) or CURRENCY and TOKEN_TYPE (Windows headers).
namespace netlicensing {
using test::envelope;
using test::item;
using test::list;
using test::readFixture;

TEST(Mapping, ErrorMessagesOfAFailedRequest) {
  InfoMapper mapper;
  traverse(mapper, readFixture("licensee_validate_failed.json"));
  ASSERT_EQ(1u, mapper.getInfos().size());
  EXPECT_EQ("Requested licensee does not exist and the productNumber is not provided", mapper.getInfos().back().getValue());
  EXPECT_EQ("NotFoundException", mapper.getInfos().back().getId());
  EXPECT_EQ("ERROR", mapper.getInfos().back().getType());
}

TEST(Mapping, SuccessfulResponseHasNoMessages) {
  InfoMapper mapper;
  traverse(mapper, readFixture("product.json"));
  EXPECT_TRUE(mapper.getInfos().empty());
}

TEST(Mapping, ProductWithDiscount) {
  StandardMapper<Product> mapper;
  traverse(mapper, readFixture("product.json"));
  ASSERT_EQ(1u, mapper.getItems().size());
  const Product& product = mapper.getItems().front();
  EXPECT_EQ("101", product.getNumber().toString());
  EXPECT_EQ("QTPro", product.getName().toString());
  ASSERT_EQ(1u, product.getDiscounts().size());
  EXPECT_EQ("10.00", product.getDiscounts().back().getTotalPrice().toString());
}

TEST(Mapping, ProductList) {
  StandardMapper<Product> mapper;
  traverse(mapper, readFixture("product_list.json"));
  EXPECT_GT(mapper.getItems().size(), 1u);
}

TEST(Mapping, PlainValidationResult) {
  ValidationResult result;
  ValidationResultMapper mapper(result);
  traverse(mapper, readFixture("licensee_validation_result_plain.json"));
  ASSERT_EQ(2u, result.getValidations().size());
  EXPECT_EQ("MM3M9XN63", *result.getValidations().begin()->second.get("productModuleNumber"));
}

TEST(Mapping, RecursiveValidationResult) {
  ValidationResult result;
  ValidationResultMapper mapper(result);
  traverse(mapper, readFixture("licensee_validation_result_recursive.json"));
  ASSERT_EQ(1u, result.getValidations().size());
  const Composition& validation = result.getProductModuleValidation("M5-DEMO");
  EXPECT_EQ("M5-DEMO", *validation.get("productModuleNumber"));
  EXPECT_FALSE(validation.getProperties().empty());
  EXPECT_TRUE(result.getProductModuleValidation("unknown").getProperties().empty());
}

TEST(Mapping, ItemsOfOtherTypesAreSkipped) {
  // a product list exported with exportSettings=true also holds ProductModule items
  StandardMapper<Product> mapper;
  traverse(mapper, envelope({item("Product", {{"number", "P1"}}), item("ProductModule", {{"number", "PM1"}})}));
  ASSERT_EQ(1u, mapper.getItems().size());
  EXPECT_EQ("P1", mapper.getItems().front().getNumber().toString());
}

TEST(Mapping, TextThatIsNotJsonGivesNothing) {
  StandardMapper<Product> mapper;
  traverse(mapper, "<html>Unauthorized</html>");
  traverse(mapper, "");
  EXPECT_TRUE(mapper.getItems().empty());
  EXPECT_TRUE(mapper.getInfos().empty());
}

TEST(Mapping, ResponsesOfTheWrongShapeAreIgnored) {
  const char* bodies[] = {
    R"({"items":[]})",
    R"({"items":"x"})",
    R"({"items":{"item":{"type":"Product"}}})",
    R"({"items":{"item":["x", 1, null]}})",
    R"({"items":{"item":[{"type":["Product"],"property":{"name":"number"}}]}})",
    R"({"items":{"item":[{"type":"Product","property":[1,"x",{"name":[1],"value":{"a":1}}],"list":[3]}]}})",
    R"({"infos":[]})",
    R"({"infos":{"info":{"id":"x"}}})",
    R"({"infos":{"info":["x",{"id":[],"type":{},"value":null}]}})",
  };
  for (const char* body : bodies) {
    StandardMapper<Product> mapper;
    EXPECT_NO_THROW(traverse(mapper, body)) << body;
  }
}

TEST(Mapping, WrongShapeOfAnErrorBodyIsARestException) {
  EXPECT_THROW(check_response(400, R"({"infos":[]})"), RestException);
}

namespace {
template<typename T>
std::string described(const std::string& type, const test::Properties& props) {
  StandardMapper<T> mapper;
  traverse(mapper, envelope({item(type, props)}));
  if (mapper.getItems().empty()) return "<no item of type " + type + ">";
  return mapper.getItems().front().toString();
}
}  // namespace

TEST(Mapping, EntitiesDescribeThemselves) {
  EXPECT_NE(std::string::npos, described<Product>("Product", {{"number", "P1"}, {"name", "Prod"}}).find("Prod"));
  EXPECT_NE(std::string::npos, described<ProductModule>("ProductModule", {{"number", "PM1"}, {"name", "Mod"}}).find("Mod"));
  EXPECT_NE(std::string::npos,
            described<LicenseTemplate>("LicenseTemplate", {{"number", "LT1"}, {"name", "Tpl"}, {"licenseType", "FEATURE"},
                                                          {"price", "1.50"}, {"currency", "EUR"}}).find("Tpl"));
  EXPECT_NE(std::string::npos, described<Licensee>("Licensee", {{"number", "L1"}, {"name", "Cust"}}).find("Cust"));
  EXPECT_NE(std::string::npos,
            described<License>("License", {{"number", "LC1"}, {"name", "Lic"}, {"price", "1.00"}, {"currency", "USD"}}).find("Lic"));
  EXPECT_NE(std::string::npos, described<Token>("Token", {{"number", "T1"}, {"tokenType", "SHOP"}}).find("SHOP"));
  EXPECT_NE(std::string::npos,
            described<Transaction>("Transaction", {{"number", "TR1"}, {"status", "CLOSED"}, {"source", "SHOP"},
                                                  {"grandTotal", "2.00"}, {"discount", "0.50"}}).find("TR1"));
  EXPECT_NE(std::string::npos,
            described<Bundle>("Bundle", {{"number", "B1"}, {"name", "Bun"}, {"price", "3.00"}, {"currency", "EUR"}}).find("Bun"));
  EXPECT_NE(std::string::npos, described<PaymentMethod>("PaymentMethod", {{"number", "PAYPAL"}}).find("PAYPAL"));
  EXPECT_NE(std::string::npos, described<LicenseType>("LicenseType", {{"name", "FEATURE"}}).find("FEATURE"));
  EXPECT_NE(std::string::npos, described<LicensingModel>("LicensingModelProperties", {{"name", "Subscription"}}).find("Subscription"));
}

TEST(Mapping, ValidationResultDescribesItself) {
  ValidationResult result;
  ValidationResultMapper mapper(result);
  traverse(mapper, readFixture("licensee_validation_result_recursive.json"));
  const std::string text = result.toString();
  EXPECT_NE(std::string::npos, text.find("M5-DEMO"));
  EXPECT_NE(std::string::npos, text.find("productModuleNumber=M5-DEMO"));
  EXPECT_EQ("{<null>}", Composition().toString());
}

TEST(Mapping, PagingInformation) {
  StandardMapper<Licensee> mapper;
  traverse(mapper, envelope({item("Licensee", {{"number", "L1"}}), item("Licensee", {{"number", "L2"}})},
                            ",\"pagenumber\":\"1\",\"itemsnumber\":\"2\",\"totalpages\":\"3\",\"totalitems\":\"6\",\"hasnext\":\"true\""));
  Page<Licensee> page = mapper.getPage();
  EXPECT_EQ(2u, page.size());
  EXPECT_EQ(1, page.getPageNumber());
  EXPECT_EQ(2, page.getItemsNumber());
  EXPECT_EQ(3, page.getTotalPages());
  EXPECT_EQ(6, page.getTotalItems());
  EXPECT_TRUE(page.hasNext());

  std::list<Licensee> plain = page;  // a Page still converts to std::list
  EXPECT_EQ(2u, plain.size());
}

TEST(Mapping, MissingPagingInformationDescribesOnePage) {
  StandardMapper<Licensee> mapper;
  traverse(mapper, envelope({item("Licensee", {{"number", "L1"}})}));
  Page<Licensee> page = mapper.getPage();
  EXPECT_EQ(0, page.getPageNumber());
  EXPECT_EQ(1, page.getItemsNumber());
  EXPECT_EQ(1, page.getTotalPages());
  EXPECT_EQ(1, page.getTotalItems());
  EXPECT_FALSE(page.hasNext());
}

TEST(Mapping, AllEntityProperties) {
  {
    StandardMapper<ProductModule> m;
    traverse(m, envelope({item("ProductModule", {{"number", "PM1"}, {"active", "false"}, {"name", "Module"},
        {"licensingModel", "Floating"}, {"productNumber", "P1"}, {"maxCheckoutValidity", "3600"}})}));
    const ProductModule& pm = m.getItems().front();
    EXPECT_EQ("PM1", pm.getNumber().toString());
    EXPECT_FALSE(pm.getActive());
    EXPECT_EQ("Module", pm.getName().toString());
    EXPECT_EQ("Floating", pm.getLicensingModel().toString());
    EXPECT_EQ("P1", pm.getProductNumber().toString());
    EXPECT_EQ("3600", pm.getProperties().at("maxCheckoutValidity").toString());
  }
  {
    StandardMapper<LicenseTemplate> m;
    traverse(m, envelope({item("LicenseTemplate", {{"number", "LT1"}, {"name", "T"}, {"licenseType", "QUANTITY"},
        {"price", "5.50"}, {"currency", "EUR"}, {"automatic", "true"}, {"hidden", "true"}, {"hideLicenses", "true"},
        {"productModuleNumber", "PM1"}, {"quantity", "10"}})}));
    const LicenseTemplate& lt = m.getItems().front();
    EXPECT_EQ(LicenseTypeEnum::QUANTITY, lt.getLicenseType());
    EXPECT_EQ("5.50", lt.getPrice().toString());
    EXPECT_EQ(Currency::EUR, lt.getCurrency());
    EXPECT_TRUE(lt.getAutomatic());
    EXPECT_TRUE(lt.getHidden());
    EXPECT_TRUE(lt.getHideLicenses());
    EXPECT_EQ("PM1", lt.getProductModuleNumber().toString());
    EXPECT_EQ("10", lt.getProperties().at("quantity").toString());
  }
  {
    StandardMapper<Licensee> m;
    traverse(m, envelope({item("Licensee", {{"number", "L1"}, {"name", "Customer"}, {"productNumber", "P1"},
        {"markedForTransfer", "true"}})}));
    const Licensee& l = m.getItems().front();
    EXPECT_EQ("Customer", l.getName().toString());
    EXPECT_EQ("P1", l.getProductNumber().toString());
    EXPECT_EQ("true", l.getProperties().at(PROP_MARKED_FOR_TRANSFER).toString());
  }
  {
    StandardMapper<License> m;
    traverse(m, envelope({item("License", {{"number", "LC1"}, {"name", "Lic"}, {"price", "1.00"}, {"currency", "USD"},
        {"hidden", "false"}, {"licenseeNumber", "L1"}, {"licenseTemplateNumber", "LT1"}})}));
    const License& l = m.getItems().front();
    EXPECT_EQ("1.00", l.getPrice().toString());
    EXPECT_EQ(Currency::USD, l.getCurrency());
    EXPECT_FALSE(l.getHidden());
    EXPECT_EQ("L1", l.getLicenseeNumber().toString());
    EXPECT_EQ("LT1", l.getLicenseTemplateNumber().toString());
  }
  {
    StandardMapper<Token> m;
    traverse(m, envelope({item("Token", {{"number", "T1"}, {"vendorNumber", "V1"}, {"tokenType", "SHOP"},
        {"expirationTime", "2026-12-09T10:00:00Z"}, {"shopURL", "https://shop"}})}));
    const Token& t = m.getItems().front();
    EXPECT_EQ(TokenType::SHOP, t.getTokenType());
    EXPECT_EQ("V1", t.getVendorNumber().toString());
    EXPECT_EQ("2026-12-09T10:00:00Z", t.getExpirationTime().toString());
    EXPECT_EQ("https://shop", t.getProperties().at(TOKEN_PROP_SHOP_URL).toString());
  }
  {
    StandardMapper<Transaction> m;
    traverse(m, envelope({item("Transaction", {{"number", "TR1"}, {"status", "CLOSED"}, {"source", "OBTAIN_BUNDLE"},
        {"grandTotal", "20.00"}, {"discount", "0"}, {"currency", "EUR"}, {"datecreated", "2026-01-01T00:00:00Z"},
        {"dateclosed", "2026-01-02T00:00:00Z"}},
        {list("licenseTransactionJoin", {{"licenseNumber", "LC1"}, {"transactionNumber", "TR1"}}),
         list("licenseTransactionJoin", {{"licenseNumber", "LC2"}, {"transactionNumber", "TR1"}})})}));
    const Transaction& t = m.getItems().front();
    EXPECT_EQ(TransactionStatus::CLOSED, t.getStatus());
    EXPECT_EQ(TransactionSource::OBTAIN_BUNDLE, t.getSource());
    EXPECT_EQ("20.00", t.getGrandTotal().toString());
    EXPECT_EQ("2026-01-02T00:00:00Z", t.getDateClosed().toString());
    ASSERT_EQ(2u, t.getLicenseTransactionJoins().size());
    EXPECT_EQ("LC2", t.getLicenseTransactionJoins().back().getLicenseNumber().toString());
    EXPECT_EQ("TR1", t.getLicenseTransactionJoins().back().getTransactionNumber().toString());
  }
  {
    StandardMapper<Bundle> m;
    traverse(m, envelope({item("Bundle", {{"number", "B1"}, {"name", "Bundle"}, {"description", "D"}, {"price", "9.00"},
        {"currency", "EUR"}, {"licenseTemplateNumbers", "LT1,LT2"}, {"staleLicenseTemplateNumbers", "LT3"}})}));
    const Bundle& b = m.getItems().front();
    EXPECT_EQ("D", b.getDescription().toString());
    EXPECT_EQ("LT1,LT2", join(b.getLicenseTemplateNumbers(), ","));
    EXPECT_EQ("LT3", b.getProperties().at(STALE_LICENSE_TEMPLATE_NUMBERS).toString());
  }
  {
    StandardMapper<Notification> m;
    traverse(m, envelope({item("Notification", {{"number", "N1"}, {"active", "true"}, {"name", "Hook"},
        {"events", "LICENSEE_CREATED,LICENSE_CREATED"}, {"protocol", "WEBHOOK"},
        {"endpoint", "https://example.com"}, {"payload", "{}"}})}));
    const Notification& n = m.getItems().front();
    EXPECT_EQ("Hook", n.getName().toString());
    EXPECT_EQ(2u, n.getEvents().size());
    EXPECT_EQ("WEBHOOK", n.getProtocol().toString());
    EXPECT_EQ("https://example.com", n.getEndpoint().toString());
    EXPECT_EQ("{}", n.getPayload().toString());
    EXPECT_NE(std::string::npos, n.toString().find("LICENSEE_CREATED,LICENSE_CREATED"));
  }
  {
    StandardMapper<Country> m;
    traverse(m, envelope({item("Country", {{"code", "DE"}, {"name", "Germany"}, {"vatPercent", "19"}, {"isEu", "true"}})}));
    const Country& c = m.getItems().front();
    EXPECT_EQ("DE", c.getCode().toString());
    EXPECT_EQ("19", c.getVatPercent().toString());
    EXPECT_TRUE(c.getIsEu());
  }
  {
    StandardMapper<PaymentMethod> m;
    traverse(m, envelope({item("PaymentMethod", {{"number", "PAYPAL"}, {"active", "true"}})}));
    EXPECT_EQ("PAYPAL", m.getItems().front().getNumber().toString());
  }
}

TEST(Mapping, XmlErrorMessages) {
  std::list<Info> infos = xml_infos(
      "<?xml version=\"1.0\"?><netlicensing xmlns:ns2=\"x\"><ns2:infos>"
      "<ns2:info id=\"NotFoundException\" type=\"error\">Requested licensee does not exist</ns2:info>"
      "</ns2:infos></netlicensing>");
  ASSERT_EQ(1u, infos.size());
  EXPECT_EQ("NotFoundException", infos.front().getId());
  EXPECT_EQ("ERROR", infos.front().getType());
  EXPECT_EQ("Requested licensee does not exist", infos.front().getValue());
  EXPECT_TRUE(xml_infos("<html><body>information </body></html>").empty());
}

}  // namespace netlicensing
