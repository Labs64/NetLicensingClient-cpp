#ifndef __EXCEPTION_H__
#define __EXCEPTION_H__

#include <list>
#include <stdexcept>
#include <string>
#include "netlicensing/info.h"

namespace netlicensing {

/**
 * @brief The request did not reach NetLicensing or got no answer, for example because of a
 * network error or a timeout.
 *
 * return_code() is the libcurl error code (CURLcode).
 */
class ServiceException : public std::runtime_error {
 private:
  int code_;
 public:
  ServiceException(const std::string& msg, int code, const std::string& details)
    : std::runtime_error(details.empty() ? msg : msg + " details: " + details), code_(code) {}

  int return_code() const {
    return code_;
  }
};

/**
 * @brief NetLicensing answered with an error.
 *
 * http_code() is the HTTP status. NetLicensing answers most errors with 400, including requests
 * for entities that do not exist. get_details() holds the messages of the response, and
 * error_id() the id of its first error, for example "NotFoundException".
 */
class RestException : public std::runtime_error {
 private:
  int code_;
  std::list<Info> details_;

  static const Info* firstError(const std::list<Info>& details) {
    for (const Info& info : details) {
      if (info.getType() == "ERROR" || info.getType() == "error") return &info;
    }
    return details.empty() ? nullptr : &details.front();
  }

  static std::string message(const std::list<Info>& details, int code) {
    std::string msg = "NetLicensing request failed with HTTP status " + std::to_string(code);
    const Info* error = firstError(details);
    if (error) {
      msg += ": " + (error->getId().empty() ? error->getValue() : error->getId() + ": " + error->getValue());
    }
    return msg;
  }

 public:
  RestException(const std::list<Info>& details, int code) :
    std::runtime_error(message(details, code)), code_(code), details_(details) {}

  int http_code() const {
    return code_;
  }

  const std::list<Info>& get_details() const {
    return details_;
  }

  /** Id of the first error in the response, or an empty string if the response held none. */
  std::string error_id() const {
    const Info* error = firstError(details_);
    return error ? error->getId() : std::string();
  }
};

class MalformedArgumentsException : public std::runtime_error {
 public:
   MalformedArgumentsException(const std::string& msg) : std::runtime_error(msg) {}
};

}  // namespace netlicensing

#endif  // __EXCEPTION_H__
