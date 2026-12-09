#ifndef __NETLICENSING_VERSION__
#define __NETLICENSING_VERSION__

// CMake reads the version from the three lines below: keep their format.
#define NETLICENSING_VERSION_MAJOR 2
#define NETLICENSING_VERSION_MINOR 11
#define NETLICENSING_VERSION_TINY  0

#define NETLICENSING_VERSION "2.11.0"

// The format of this version is MMmmtt: M = major, m = minor, t = tiny.
#define NETLICENSING_VERSION_NUM ((NETLICENSING_VERSION_MAJOR * 10000) + (NETLICENSING_VERSION_MINOR * 100) + NETLICENSING_VERSION_TINY)

// Old name of NETLICENSING_VERSION_NUM, kept for existing code.
#define LIBED2K_VERSION_NUM NETLICENSING_VERSION_NUM

#define NL_XSTR(a) NL_STR(a)
#define NL_STR(a) #a

#if defined(__linux__)
  #define NL_PLAT "Linux"
#elif defined(__APPLE__)
  #define NL_PLAT "macOS"
#elif defined(_WIN32)
  #define NL_PLAT "Windows"
#else
  #define NL_PLAT "Unknown"
#endif

#if defined(_MSC_VER)
  #define NL_CPP "MSVC"
  #define NL_CPP_VER NL_XSTR(_MSC_VER)
#elif defined(__clang__)
  #define NL_CPP "Clang"
  #define NL_CPP_VER NL_XSTR(__clang_major__.__clang_minor__.__clang_patchlevel__)
#elif defined(__GNUC__)
  #define NL_CPP "GCC"
  #define NL_CPP_VER NL_XSTR(__GNUC__.__GNUC_MINOR__.__GNUC_PATCHLEVEL__)
#else
  #define NL_CPP "Unknown"
  #define NL_CPP_VER ""
#endif

#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || defined(_M_ARM64) || defined(__LP64__)
  #define NL_ARCH "64"
#else
  #define NL_ARCH "32"
#endif

#endif //__NETLICENSING_VERSION__
