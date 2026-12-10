<a href="https://netlicensing.io"><img src="https://netlicensing.io/img/netlicensing-stage-twitter.jpg" alt="Labs64 NetLicensing"></a>

# NetLicensing Client for C++

Official C++ client, built for [Labs64 NetLicensing](https://netlicensing.io).

[![CI](https://github.com/Labs64/NetLicensingClient-cpp/actions/workflows/netlicensing-cpp-ci.yml/badge.svg?branch=master)](https://github.com/Labs64/NetLicensingClient-cpp/actions/workflows/netlicensing-cpp-ci.yml)
[![Release](https://img.shields.io/github/v/release/Labs64/NetLicensingClient-cpp)](https://github.com/Labs64/NetLicensingClient-cpp/releases/latest)
[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://github.com/Labs64/NetLicensingClient-cpp/blob/master/LICENSE)
[![Wiki](https://img.shields.io/badge/Documentation-Wiki-AB6543.svg)](https://netlicensing.io/wiki/)

Validate licenses in your application, and manage products, customers and licenses from your backend. Needs C++14, CMake 3.16+ and libcurl.

## Install

Add it with CMake:

```cmake
include(FetchContent)
FetchContent_Declare(netlicensing
  GIT_REPOSITORY https://github.com/Labs64/NetLicensingClient-cpp.git
  GIT_TAG 2.11.0)
FetchContent_MakeAvailable(netlicensing)

target_link_libraries(your_app PRIVATE netlicensing::netlicensing)
```

## Quickstart

Check whether a customer may use your product:

```cpp
#include <iostream>
#include <netlicensing/netlicensing.h>

int main() {
  using namespace netlicensing;

  Context ctx;
  ctx.set_base_url("https://go.netlicensing.io/core/v2/rest");
  ctx.set_security_mode(Context::APIKEY_IDENTIFICATION);
  ctx.set_api_key("YOUR_API_KEY");

  ValidationParameters parameters;
  parameters.setProductNumber("P001");

  ValidationResult result = LicenseeService::validate(ctx, "customer-42", parameters);

  auto valid = result.getProductModuleValidation("M001").get("valid");
  std::cout << "licensed: " << (valid && *valid == "true" ? "yes" : "no") << std::endl;
}
```

Replace `YOUR_API_KEY` with an [API key](https://netlicensing.io/wiki/security) (use the role `ROLE_APIKEY_LICENSEE` in software you ship), `P001` with your product number and `M001` with your product module number. `customer-42` is your own ID for the customer.

## Documentation

| Read | For |
|---|---|
| [Licensing models](https://netlicensing.io/wiki/licensing-models) | Try & Buy, Subscription, Floating, Node-Locked and more |
| [Security](https://netlicensing.io/wiki/security) | API keys and roles |
| [Offline validation](https://netlicensing.io/wiki/offline-license-validation) | keep licensing without a connection |
| [REST API](https://netlicensing.io/wiki/restful-api) | every operation and field |
| [Demo program](https://github.com/Labs64/NetLicensingClient-cpp/tree/master/client_demo) | a walk through the services |

Found a bug or missing something? [Open an issue](https://github.com/Labs64/NetLicensingClient-cpp/issues). Pull requests are welcome.

## License

[Apache License 2.0](https://github.com/Labs64/NetLicensingClient-cpp/blob/master/LICENSE). Bundled jsoncpp is [MIT licensed](https://github.com/Labs64/NetLicensingClient-cpp/blob/master/third_party/jsoncpp/LICENSE).
