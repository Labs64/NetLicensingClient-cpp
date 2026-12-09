#ifndef __CONTEXT_H__
#define __CONTEXT_H__

#include <memory>
#include <string>

#include "netlicensing/converters.h"

namespace netlicensing {

/**
 * @brief Connection settings and HTTP transport for calls to NetLicensing.
 *
 * Set the base URL and the credentials, then pass the context to the service functions.
 * A context holds one connection and is not thread-safe: use one context per thread.
 */
class Context {
 public:
  enum SecurityMode {
    BASIC_AUTHENTICATION,    ///< vendor username and password
    APIKEY_IDENTIFICATION,   ///< API key, see set_api_key()
    ANONYMOUS_IDENTIFICATION ///< no credentials
  };

  Context();
  ~Context();

  void set_username(const std::string&);
  void set_password(const std::string&);
  void set_base_url(const std::string&);
  void set_api_key(const std::string&);
  void set_vendor_number(const std::string&);
  void set_security_mode(SecurityMode);

  /**
   * Maximum time for one request, in milliseconds, including the connection. 0 means no limit.
   * The default is 100000 (100 seconds).
   */
  void set_timeout(long milliseconds);

  std::string username() const;
  std::string password() const;
  std::string base_url() const;
  std::string api_key() const;
  std::string vendor_number() const;
  SecurityMode security_mode() const;
  long timeout() const;

  // Low-level requests. `endpoint` is relative to the base URL. Parameter names and values are
  // sent as they are: the context encodes them. The response body is returned and http_code is
  // set to the HTTP status. `accept` is the media type to ask for, JSON if null.
  std::string post(const std::string& endpoint, const parameters_type& params, long& http_code,
                   const char* accept = nullptr);
  std::string get(const std::string& endpoint, const parameters_type& params, long& http_code,
                  const char* accept = nullptr);
  std::string del(const std::string& endpoint, const parameters_type& params, long& http_code);

 private:
  const std::string& user() const;
  const std::string& pass() const;
  Context(const Context&);
  Context& operator=(const Context&);
  class NetworkService;
  std::unique_ptr<NetworkService> network_service_;

  std::string username_;
  std::string password_;
  std::string base_url_;
  std::string api_key_;
  std::string vendor_number_;
  SecurityMode mode_;
  long timeout_ms_;
};

// for unit testing
extern std::string url_with_parameters(const std::string& url, const parameters_type& params);

/**
 * @brief returns url encoded string
 */
extern std::string escape_string(const std::string& s);
}

#endif //__CONTEXT_H__
