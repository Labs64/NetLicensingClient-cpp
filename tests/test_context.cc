#include <gtest/gtest.h>

#include "netlicensing/context.h"
#include "netlicensing/exception.h"
#include "netlicensing/version.h"

// Tests live in the library's namespace: its names then hide global ones of system headers,
// such as FixedPoint (macOS MacTypes.h) or CURRENCY and TOKEN_TYPE (Windows headers).
namespace netlicensing {

TEST(Context, QueryParametersAreAppendedAndEncoded) {
  EXPECT_EQ("http:///xxx/v/", url_with_parameters("http:///xxx/v/", parameters_type()));

  parameters_type params;
  params.push_back(std::make_pair("k1", "p1"));
  EXPECT_EQ("http://host?k1=p1", url_with_parameters("http://host", params));
  params.push_back(std::make_pair("k2", "p2"));
  EXPECT_EQ("http://host?k1=p1&k2=p2", url_with_parameters("http://host", params));
  EXPECT_EQ("http://host?a=b&k1=p1&k2=p2", url_with_parameters("http://host?a=b", params));

  parameters_type special;
  special.push_back(std::make_pair("filter", "page=0;items=10 x"));
  EXPECT_EQ("http://host?filter=page%3D0%3Bitems%3D10%20x", url_with_parameters("http://host", special));
}

TEST(Context, EscapeStringKeepsUnreservedCharacters) {
  EXPECT_EQ("abcXYZ019-_.~!*()", escape_string("abcXYZ019-_.~!*()"));
  EXPECT_EQ("a%20b%26c%3Dd%2F%40%2B%25", escape_string("a b&c=d/@+%"));
  EXPECT_EQ("%C3%A4", escape_string("\xc3\xa4"));
  EXPECT_EQ("", escape_string(""));
}

TEST(Context, SettingsAreKept) {
  Context ctx;
  EXPECT_EQ(Context::BASIC_AUTHENTICATION, ctx.security_mode());
  EXPECT_EQ(100000, ctx.timeout());

  ctx.set_base_url("https://go.netlicensing.io/core/v2/rest/");
  ctx.set_username("user");
  ctx.set_password("secret");
  ctx.set_api_key("key");
  ctx.set_vendor_number("V1");
  ctx.set_security_mode(Context::APIKEY_IDENTIFICATION);
  ctx.set_timeout(5000);

  EXPECT_EQ("https://go.netlicensing.io/core/v2/rest", ctx.base_url());
  EXPECT_EQ("user", ctx.username());
  EXPECT_EQ("secret", ctx.password());
  EXPECT_EQ("key", ctx.api_key());
  EXPECT_EQ("V1", ctx.vendor_number());
  EXPECT_EQ(Context::APIKEY_IDENTIFICATION, ctx.security_mode());
  EXPECT_EQ(5000, ctx.timeout());
}

TEST(Context, BaseUrlDefaultsToTheProductionApi) {
  Context ctx;
  EXPECT_EQ("https://go.netlicensing.io/core/v2/rest", ctx.base_url());
  ctx.set_base_url("http://localhost:8080/");
  EXPECT_EQ("http://localhost:8080", ctx.base_url());
}

TEST(Context, InvalidSettingsAreRejected) {
  Context ctx;
  EXPECT_THROW(ctx.set_base_url(""), MalformedArgumentsException);
  EXPECT_THROW(ctx.set_timeout(-1), MalformedArgumentsException);
}

TEST(Context, UnreachableServerThrowsServiceException) {
  Context ctx;
  ctx.set_base_url("http://127.0.0.1:1/core/v2/rest");
  ctx.set_timeout(2000);
  long http_code = 0;
  try {
    ctx.get("product", parameters_type(), http_code);
    FAIL() << "expected ServiceException";
  } catch (const ServiceException& e) {
    EXPECT_NE(0, e.return_code());
  }
}

TEST(Version, MacrosAgree) {
  EXPECT_EQ(std::to_string(NETLICENSING_VERSION_MAJOR) + "." + std::to_string(NETLICENSING_VERSION_MINOR) + "." +
            std::to_string(NETLICENSING_VERSION_TINY), NETLICENSING_VERSION);
  EXPECT_EQ(NETLICENSING_VERSION_MAJOR * 10000 + NETLICENSING_VERSION_MINOR * 100 + NETLICENSING_VERSION_TINY,
            NETLICENSING_VERSION_NUM);
}

}  // namespace netlicensing
