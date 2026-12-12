// The list of response-only fields shared by all NetLicensing clients (fixtures/read-only-fields.json).
#include <gtest/gtest.h>
#include <json/json.h>

#include "netlicensing/netlicensing.h"
#include "support.h"

namespace netlicensing {
namespace {

Json::Value fields() {
  Json::Value root;
  std::istringstream in(test::readFixture("read-only-fields.json"));
  in >> root;
  return root;
}

// reads the entity from a server response and returns the form fields an update would send
template <typename Wrapper>
std::map<std::string, std::string> roundTrip(const Json::Value& testCase) {
  Wrapper wrapper;
  wrapper.addProperty("number", "X1");
  wrapper.addProperty("myCustom", "keep");
  for (const char* part : {"required", "readOnly", "sent"}) {
    for (const auto& name : testCase[part].getMemberNames()) {
      wrapper.addProperty(name, testCase[part][name].asString());
    }
  }
  std::map<std::string, std::string> form;
  for (const auto& param : toParametersList(wrapper.getItem())) form[param.first] = param.second;
  return form;
}

template <typename Wrapper>
void check(const std::string& type) {
  SCOPED_TRACE(type);
  const Json::Value testCase = fields()[type];
  const auto form = roundTrip<Wrapper>(testCase);
  for (const auto& name : testCase["readOnly"].getMemberNames()) EXPECT_EQ(0u, form.count(name)) << name;
  for (const auto& name : testCase["sent"].getMemberNames()) EXPECT_EQ(1u, form.count(name)) << name;
  EXPECT_EQ(1u, form.count("myCustom"));
}

TEST(ReadOnlyFields, AreNotSentBack) {
  check<ProductWrapper>("Product");
  check<ProductModuleWrapper>("ProductModule");
  check<LicenseTemplateWrapper>("LicenseTemplate");
  check<LicenseeWrapper>("Licensee");
  check<LicenseWrapper>("License");
  check<TransactionWrapper>("Transaction");
  check<TokenWrapper>("Token");
  check<BundleWrapper>("Bundle");
}

TEST(Date, ConvertsToAndFromTimePoints) {
  using std::chrono::milliseconds;
  using std::chrono::system_clock;
  const system_clock::time_point time = Date("2026-01-31T12:30:15.250Z").toTimePoint();
  EXPECT_EQ("2026-01-31T12:30:15.250Z", Date(time).toString());
  EXPECT_EQ(time, Date("2026-01-31T14:30:15.25+02:00").toTimePoint());
  EXPECT_EQ(time, Date("2026-01-31T11:30:15.250-01:00").toTimePoint());
  EXPECT_EQ(0, Date("1970-01-01T00:00:00Z").toTimePoint().time_since_epoch().count());
  EXPECT_EQ("1969-12-31T23:59:59.999Z", Date(system_clock::time_point(milliseconds(-1))).toString());
  EXPECT_FALSE(Date().isSet());
  EXPECT_TRUE(Date(time).isSet());
}

TEST(Date, RejectsTextThatIsNotADate) {
  for (const char* text : {"", "yesterday", "2026-01-31", "2026-02-30T00:00:00Z", "2026-13-01T00:00:00Z",
                           "2026-01-01T24:00:00Z", "2026-01-01T00:00:00", "2026-01-01T00:00:00.Z",
                           "2026-01-01T00:00:00Zx"}) {
    EXPECT_THROW(Date(std::string(text)).toTimePoint(), MalformedArgumentsException) << text;
  }
}

TEST(Date, NeverReturnsAWrongTimeForDistantYears) {
  for (const char* text : {"9999-12-31T23:59:59.000Z", "0001-01-01T00:00:00.000Z"}) {
    try {
      EXPECT_EQ(text, Date(Date(std::string(text)).toTimePoint()).toString());
    } catch (const MalformedArgumentsException&) {
      // out of the range of system_clock on this platform
    }
  }
}

TEST(Date, IgnoresTheGroupingOfTheGlobalLocale) {
  struct Grouping : std::numpunct<char> {
    char do_thousands_sep() const override { return ','; }
    std::string do_grouping() const override { return "\3"; }
  };
  const std::locale previous = std::locale::global(std::locale(std::locale::classic(), new Grouping));
  const std::string text = Date(std::chrono::system_clock::time_point()).toString();
  std::locale::global(previous);
  EXPECT_EQ("1970-01-01T00:00:00.000Z", text);
}

}  // namespace
}  // namespace netlicensing
