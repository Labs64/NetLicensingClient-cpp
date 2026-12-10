<a href="https://netlicensing.io"><img src="https://netlicensing.io/img/netlicensing-stage-twitter.jpg" alt="Innovative License Management Solution"></a>

# [Labs64 NetLicensing](https://netlicensing.io) Client (C++)

[![Build Status](https://github.com/Labs64/NetLicensingClient-cpp/actions/workflows/netlicensing-cpp-ci.yml/badge.svg?branch=master)](https://github.com/Labs64/NetLicensingClient-cpp/actions/workflows/netlicensing-cpp-ci.yml)
[![Apache License 2.0](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://github.com/Labs64/NetLicensingClient-cpp/blob/master/LICENSE)
[![📖 Documentation](https://img.shields.io/badge/📖%20Documentation-Wiki-AB6543.svg)](https://netlicensing.io/wiki/restful-api)

A C++ library for the [NetLicensing RESTful API](https://netlicensing.io/wiki/restful-api). Use it to
validate licenses from your application, and to manage products, licensees and licenses from your
back office.

## Requirements

- A C++14 compiler: GCC 5+, Clang 3.4+, MSVC 2017+ or Xcode
- CMake 3.16 or newer
- [libcurl](https://curl.se/libcurl/) with its development files

[jsoncpp](https://github.com/open-source-parsers/jsoncpp) comes with the library. To use an installed
jsoncpp instead, configure with `-DNETLICENSING_USE_SYSTEM_JSONCPP=ON`.

## Build

Linux (Debian, Ubuntu):

```sh
sudo apt-get install cmake g++ libcurl4-openssl-dev
cmake -S . -B build
cmake --build build
```

macOS: install the Xcode command line tools and CMake (`brew install cmake`). macOS ships libcurl.
Then run the two `cmake` commands above.

Windows: get libcurl from [vcpkg](https://vcpkg.io) and pass its toolchain file to CMake:

```bat
vcpkg install curl:x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
cmake --build build --config Release
```

The build produces the static library `netlicensing` and the demo program `netlicensing-client-demo`.

### Static linking

`netlicensing` is always a static library. To link libcurl statically as well on Windows, use a
static vcpkg triplet. Choose the C runtime with `CMAKE_MSVC_RUNTIME_LIBRARY`, and build libcurl and
your application with the same one: mixing them gives warning LNK4098.

```bat
rem static libcurl, C runtime as a DLL (/MD)
vcpkg install curl:x64-windows-static-md
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static-md

rem everything static, including the C runtime (/MT)
vcpkg install curl:x64-windows-static
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
```

On Linux and macOS, CMake links the libcurl it finds; point `CMAKE_PREFIX_PATH` at a static build
of libcurl to link it statically.

## Use it in your project

With CMake, add the library to your build and link the `netlicensing::netlicensing` target:

```cmake
include(FetchContent)
FetchContent_Declare(netlicensing
  GIT_REPOSITORY https://github.com/Labs64/NetLicensingClient-cpp.git
  GIT_TAG 2.11.0)
FetchContent_MakeAvailable(netlicensing)

target_link_libraries(your_app PRIVATE netlicensing::netlicensing)
```

Or install it (`cmake --install build --prefix <dir>`) and use `find_package(netlicensing 2.11 REQUIRED)`
with the same target.

## Validate a license

```cpp
#include <iostream>
#include <netlicensing/netlicensing.h>

int main() {
  using namespace netlicensing;

  Context ctx;
  ctx.set_base_url("https://go.netlicensing.io/core/v2/rest");
  ctx.set_security_mode(Context::APIKEY_IDENTIFICATION);
  ctx.set_api_key("your-api-key");

  ValidationParameters parameters;
  parameters.setProductNumber("P001");  // lets NetLicensing create the licensee on first use

  try {
    ValidationResult result = LicenseeService::validate(ctx, "customer-42", parameters);
    std::shared_ptr<std::string> valid = result.getProductModuleValidation("M001").get("valid");
    std::cout << "Licensed: " << (valid && *valid == "true" ? "yes" : "no") << std::endl;
  } catch (const RestException& e) {
    std::cerr << e.what() << std::endl;  // NetLicensing answered with an error
  } catch (const ServiceException& e) {
    std::cerr << e.what() << std::endl;  // no answer: network error or timeout
  }
}
```

Use an API key with the role `ROLE_APIKEY_LICENSEE` in software you ship to customers, never your
vendor password. See [Security](https://netlicensing.io/wiki/security).

Licensing models take extra validation parameters per product module, for example a session for
Floating or a node secret for NodeLocked:

```cpp
parameters.setProductModuleValidationParameters("M001", "sessionId", "session-1");
parameters.setProductModuleValidationParameters("M001", "action", "checkOut");
```

`setDryRun(true)` validates without saving anything, such as a checked-out session or a recorded use.

## Services

Each service is a class with static functions that take the `Context` first.

| Service | Operations |
|---|---|
| `ProductService` | `get`, `create`, `update`, `del`, `list`, `resolveDiscount` |
| `ProductModuleService` | `get`, `create`, `update`, `del`, `list` |
| `LicenseTemplateService` | `get`, `create`, `update`, `del`, `list` |
| `LicenseeService` | `get`, `create`, `update`, `del`, `list`, `validate`, `retrieveValidationFile`, `transfer` |
| `LicenseService` | `get`, `create`, `update`, `del`, `list` |
| `TransactionService` | `get`, `create`, `update`, `list`, `sendOrderConfirmation` |
| `TokenService` | `get`, `create`, `del`, `list` |
| `PaymentMethodService` | `get`, `update`, `list` |
| `BundleService` | `get`, `create`, `update`, `del`, `list`, `obtain` |
| `NotificationService` | `get`, `create`, `update`, `del`, `list` |
| `UtilityService` | `listCountries`, `listLicensingModels`, `listLicenseTypes`, `listCurrencies` |
| `LicensingModelService` | `renderPricingTable` |
| `ReportingService` | `getReport` |

The [API reference](https://netlicensing.io/wiki/restful-api) describes each operation and its fields.
Fields without a setter, for example the `timeVolume` of a license template, are custom properties:
set them with `addProperty` and read them with `getProperties`. The constants for their names are in
`netlicensing/constants.h`.

### Updates

`update` sends only the fields you set on the object, and NetLicensing keeps the others. To change
one field, set it on a new object:

```cpp
Licensee change;
change.setName("New name");
LicenseeService::update(ctx, "customer-42", change);
```

`active` is always sent and is `true` unless you set it, so `update` also activates an inactive entity.

### Lists and paging

`list` returns a `Page`: a `std::list` with the paging information of the response. Choose the page
with the filter:

```cpp
Page<Licensee> page = LicenseeService::list(ctx, "page=0;items=50");
std::cout << page.size() << " of " << page.getTotalItems() << std::endl;
if (page.hasNext()) { /* ask for "page=1;items=50" */ }
```

A filter is a `;`-separated list of `key=value` pairs. Pass an empty string for the defaults.

### Errors

- `RestException`: NetLicensing answered with an error. `http_code()` is the HTTP status,
  `error_id()` the error, for example `NotFoundException`, and `get_details()` all messages of the
  response. NetLicensing answers a request for an entity that does not exist with status 400.
- `ServiceException`: there was no answer, for example because of a network error or the timeout
  set with `Context::set_timeout` (100 seconds by default). `return_code()` is the libcurl error.
- `MalformedArgumentsException`: an argument the library could not use, for example a price in
  the wrong format.

### Offline validation

`LicenseeService::retrieveValidationFile` returns the validation response as XML, so your
application can store it and check it later without a connection. Call `setForOfflineUse(true)` on
the validation parameters, and use an API key with a private key so that the file is signed. See
[Offline validation](https://netlicensing.io/wiki/offline-validation). The library does not check
the signature itself.

### Threads

A `Context` holds one connection and is not thread-safe. Use one context per thread.

### Name clashes with system headers

Some system headers declare global names that the library also uses: `FixedPoint` in Apple's
`MacTypes.h`, `CURRENCY` and `TOKEN_TYPE` in the Windows headers. If your code includes them, write
`netlicensing::FixedPoint` and so on rather than relying on `using namespace netlicensing`.

## Demo

`netlicensing-client-demo` goes through the services with the public demo account (`demo`/`demo`)
and deletes what it created at the end. To use your own account, set `NETLICENSING_USERNAME` and
`NETLICENSING_PASSWORD`.

## Tests

The tests use [GoogleTest](https://github.com/google/googletest) and a local HTTP server
([cpp-httplib](https://github.com/yhirose/cpp-httplib)) that plays NetLicensing, so they do not need
the network after CMake has downloaded both:

```sh
cmake -S . -B build -DNETLICENSING_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Changes in 2.11

2.11 keeps the API of 2.10, apart from the renamed macros in the last point. A few things work
differently:

- `update` sends only the fields that were set (see [Updates](#updates)). Before, unset text fields
  were sent empty and cleared on the server.
- `create` and `update` of a license no longer send `price` and `currency`: they are read-only and
  copied from the license template.
- `list` returns a `Page`, which is a `std::list`.
- `LicenseeService::transfer` throws `RestException` when the transfer fails. Before, failures were
  ignored.
- Validation parameters are encoded once. Before, values with characters such as `@`, `+` or spaces
  were encoded twice and reached NetLicensing changed.
- `ValidationResult::getTtl` is read as UTC. It is 0 when the response has no ttl.
- `RestException::what()` names the HTTP status and the first error instead of "REST error".
- The tests no longer need Boost. `-DBUILD_TESTS=ON` still works and downloads GoogleTest.
- The macros `str` and `xstr` of `version.h` are now `NL_STR` and `NL_XSTR`.

Release notes for each version are on the [releases page](https://github.com/Labs64/NetLicensingClient-cpp/releases).

## License

Apache License 2.0, see [LICENSE](LICENSE). jsoncpp is under the MIT license, see
[third_party/jsoncpp/LICENSE](third_party/jsoncpp/LICENSE).
