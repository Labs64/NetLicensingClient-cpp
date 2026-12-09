cmake_minimum_required(VERSION 3.16...3.31)

# The version is kept in one place: include/netlicensing/version.h
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/netlicensing/version.h" _nl_version_lines
     REGEX "^#define NETLICENSING_VERSION_(MAJOR|MINOR|TINY) ")
foreach(_line IN LISTS _nl_version_lines)
  if(_line MATCHES "^#define NETLICENSING_VERSION_(MAJOR|MINOR|TINY) +([0-9]+)")
    set(_nl_${CMAKE_MATCH_1} ${CMAKE_MATCH_2})
  endif()
endforeach()

project(netlicensing
        VERSION ${_nl_MAJOR}.${_nl_MINOR}.${_nl_TINY}
        DESCRIPTION "C++ client for the Labs64 NetLicensing RESTful API"
        HOMEPAGE_URL "https://netlicensing.io"
        LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(_nl_top_level ON)
else()
  set(_nl_top_level OFF)
endif()

option(NETLICENSING_BUILD_TESTS "Build the unit tests (downloads GoogleTest and cpp-httplib)" OFF)
option(NETLICENSING_BUILD_DEMO "Build the demo client" ${_nl_top_level})
option(NETLICENSING_USE_SYSTEM_JSONCPP "Use an installed jsoncpp instead of the bundled copy" OFF)
option(NETLICENSING_INSTALL "Generate the install target" ${_nl_top_level})

# BUILD_TESTS is the option name of earlier versions
if(BUILD_TESTS)
  set(NETLICENSING_BUILD_TESTS ON)
endif()

include(GNUInstallDirs)
find_package(CURL REQUIRED)

# ---------------------------------------------------------------- library

add_library(netlicensing STATIC
  src/context.cc
  src/netlicensing.cc
  src/validation_result.cc)
add_library(netlicensing::netlicensing ALIAS netlicensing)

target_compile_features(netlicensing PUBLIC cxx_std_14)
target_include_directories(netlicensing PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(netlicensing PRIVATE CURL::libcurl)

if(NETLICENSING_USE_SYSTEM_JSONCPP)
  find_package(jsoncpp CONFIG REQUIRED)
  if(TARGET JsonCpp::JsonCpp)
    target_link_libraries(netlicensing PUBLIC JsonCpp::JsonCpp)
  elseif(TARGET jsoncpp_lib)
    target_link_libraries(netlicensing PUBLIC jsoncpp_lib)
  else()
    target_link_libraries(netlicensing PUBLIC jsoncpp_static)
  endif()
else()
  target_sources(netlicensing PRIVATE third_party/jsoncpp/jsoncpp.cpp)
  # third-party code: its warnings are not ours to fix
  set_source_files_properties(third_party/jsoncpp/jsoncpp.cpp PROPERTIES COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/w,-w>")
  target_include_directories(netlicensing PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/third_party/jsoncpp/include>)
endif()

if(MSVC)
  target_compile_options(netlicensing PRIVATE /W3)
else()
  target_compile_options(netlicensing PRIVATE -Wall -Wextra)
endif()

set_target_properties(netlicensing PROPERTIES
  VERSION ${PROJECT_VERSION}
  POSITION_INDEPENDENT_CODE ON)

# ------------------------------------------------------------------- demo

if(NETLICENSING_BUILD_DEMO)
  add_executable(netlicensing-client-demo client_demo/netlicensing_client_demo.cc)
  target_link_libraries(netlicensing-client-demo PRIVATE netlicensing)
endif()

# ------------------------------------------------------------------ tests

if(NETLICENSING_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

# ---------------------------------------------------------------- install

if(NETLICENSING_INSTALL)
  include(CMakePackageConfigHelpers)

  install(TARGETS netlicensing EXPORT netlicensingTargets
          ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(DIRECTORY include/netlicensing DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  if(NOT NETLICENSING_USE_SYSTEM_JSONCPP)
    install(DIRECTORY third_party/jsoncpp/include/json DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  endif()

  install(EXPORT netlicensingTargets
          NAMESPACE netlicensing::
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/netlicensing)

  configure_package_config_file(cmake/netlicensingConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/netlicensingConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/netlicensing)
  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/netlicensingConfigVersion.cmake
    COMPATIBILITY SameMajorVersion)
  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/netlicensingConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/netlicensingConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/netlicensing)
endif()
