include(FetchContent)

FetchContent_Declare(googletest
  URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
  URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5)
FetchContent_Declare(httplib
  URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.70.0.tar.gz
  URL_HASH SHA256=8692d235059c79e96967688f172e9db0ae3a3aebceeeadbe8606f28418775a48)

# Build GoogleTest with the same C runtime as the library: the DLL runtime by default, the static
# one when CMAKE_MSVC_RUNTIME_LIBRARY asks for it. Mixing them gives warning LNK4098.
if(NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY OR CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "DLL")
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
endif()
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
# the fake server of the tests speaks plain HTTP: no TLS or compression needed
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZLIB_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_BROTLI_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZSTD_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest httplib)

add_executable(netlicensing_tests
  test_context.cc
  test_datatypes.cc
  test_mapping.cc
  test_services.cc
  test_read_only_fields.cc)
target_compile_features(netlicensing_tests PRIVATE cxx_std_17)
target_link_libraries(netlicensing_tests PRIVATE netlicensing GTest::gtest_main httplib::httplib)
target_compile_definitions(netlicensing_tests PRIVATE
  NETLICENSING_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/json")
if(NOT MSVC)
  # the tests call the deprecated functions on purpose, to check that they still work
  target_compile_options(netlicensing_tests PRIVATE -Wno-deprecated-declarations)
endif()

include(GoogleTest)
gtest_discover_tests(netlicensing_tests DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 60)
