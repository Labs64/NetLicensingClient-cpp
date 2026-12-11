#include "netlicensing/context.h"
#include "netlicensing/version.h"
#include "netlicensing/exception.h"

#include <curl/curl.h>

#include <cassert>
#include <cstring>
#include <mutex>

namespace netlicensing {

// Characters left as they are by escape_string: the unreserved characters of RFC 3986 plus
// "!*()", which earlier versions did not encode either. Everything else is percent-encoded.
static const char unreserved_chars[] =
  "-_!.~*()"
  "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
  "0123456789";

// upper case, as RFC 3986 recommends
static const char hex_chars[] = "0123456789ABCDEF";

std::string escape_string(const std::string& s) {
  std::string ret;
  ret.reserve(s.size());
  for (char c : s) {
    if (c != 0 && std::strchr(unreserved_chars, c)) {
      ret += c;
    } else {
      ret += '%';
      ret += hex_chars[static_cast<unsigned char>(c) >> 4];
      ret += hex_chars[static_cast<unsigned char>(c) & 15];
    }
  }
  return ret;
}

// name=value&name=value, with names and values encoded once
static std::string form_encode(const parameters_type& params) {
  std::string encoded;
  for (const auto& param : params) {
    if (!encoded.empty()) encoded += '&';
    encoded += escape_string(param.first) + "=" + escape_string(param.second);
  }
  return encoded;
}

std::string url_with_parameters(const std::string& url, const parameters_type& params) {
  if (params.empty()) return url;
  return url + (url.find('?') == std::string::npos ? '?' : '&') + form_encode(params);
}

static size_t write_callback(char* data, size_t size, size_t nmemb, void* userdata) {
  std::string* response = static_cast<std::string*>(userdata);
  response->append(data, size * nmemb);
  return size * nmemb;
}

/**
 * @brief HTTP transport based on libcurl
 */
class Context::NetworkService {
 public:
  enum RequestType {
    GET,
    POST,
    DEL
  };

  NetworkService() : handle_(nullptr) {
    // curl_global_init is not thread-safe: run it once, before the first handle is created
    static std::once_flag curl_initialized;
    std::call_once(curl_initialized, [] { curl_global_init(CURL_GLOBAL_DEFAULT); });
    handle_ = curl_easy_init();
    if (!handle_) throw ServiceException("Could not initialize libcurl", CURLE_FAILED_INIT, "");
  }

  ~NetworkService() {
    curl_easy_cleanup(handle_);
  }

  std::string send_request(RequestType type,
                           const std::string& url,
                           const parameters_type& params,
                           const std::string& username,
                           const std::string& password,
                           const char* accept,
                           long timeout_ms,
                           long& http_code) {
    std::string response_body;
    std::string request_url = url;
    std::string request_body;

    curl_easy_reset(handle_);
    curl_easy_setopt(handle_, CURLOPT_USERAGENT, user_agent);
    curl_easy_setopt(handle_, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(handle_, CURLOPT_TIMEOUT_MS, timeout_ms);

    curl_slist* header = nullptr;
    if (type == POST) {
      request_body = form_encode(params);
      curl_easy_setopt(handle_, CURLOPT_POST, 1L);
      curl_easy_setopt(handle_, CURLOPT_POSTFIELDSIZE, static_cast<long>(request_body.size()));
      curl_easy_setopt(handle_, CURLOPT_POSTFIELDS, request_body.c_str());
      header = curl_slist_append(header, "Content-Type: application/x-www-form-urlencoded");
    } else {
      request_url = url_with_parameters(url, params);
      if (type == DEL) curl_easy_setopt(handle_, CURLOPT_CUSTOMREQUEST, "DELETE");
    }
    curl_easy_setopt(handle_, CURLOPT_URL, request_url.c_str());

    curl_easy_setopt(handle_, CURLOPT_WRITEFUNCTION, &write_callback);
    curl_easy_setopt(handle_, CURLOPT_WRITEDATA, &response_body);

    if (!username.empty()) {
      curl_easy_setopt(handle_, CURLOPT_HTTPAUTH, CURLAUTH_BASIC);
      curl_easy_setopt(handle_, CURLOPT_USERNAME, username.c_str());
      curl_easy_setopt(handle_, CURLOPT_PASSWORD, password.c_str());
    }

    header = curl_slist_append(header, (std::string("Accept: ") + (accept ? accept : "application/json")).c_str());
    curl_easy_setopt(handle_, CURLOPT_HTTPHEADER, header);

    char errors[CURL_ERROR_SIZE];
    errors[0] = '\0';
    curl_easy_setopt(handle_, CURLOPT_ERRORBUFFER, errors);

    CURLcode res = curl_easy_perform(handle_);
    // the buffer is gone when this function returns, but the handle lives on
    curl_easy_setopt(handle_, CURLOPT_ERRORBUFFER, nullptr);
    curl_slist_free_all(header);

    if (res != CURLE_OK) throw ServiceException(curl_easy_strerror(res), res, errors);

    http_code = 0;
    curl_easy_getinfo(handle_, CURLINFO_RESPONSE_CODE, &http_code);
    return response_body;
  }

 private:
  static const char* const user_agent;
  CURL* handle_;
};

const char* const Context::NetworkService::user_agent =
    "NetLicensing/C++ " NETLICENSING_VERSION "/" NL_CPP NL_ARCH "," NL_CPP_VER "," NL_PLAT " (https://netlicensing.io)";

static const std::string api_key_user("apiKey");
static const std::string no_credentials;

Context::Context()
  : network_service_(new NetworkService()), base_url_("https://go.netlicensing.io/core/v2/rest"),
    mode_(BASIC_AUTHENTICATION), timeout_ms_(100000) {
}

Context::~Context() = default;

void Context::set_username(const std::string& username) {
  username_ = username;
}

void Context::set_password(const std::string& password) {
  password_ = password;
}

void Context::set_base_url(const std::string& url) {
  if (url.empty()) throw MalformedArgumentsException("Base url can not be empty");
  base_url_ = url;
  if (base_url_.back() == '/') {
    base_url_.pop_back();
  }
}

void Context::set_api_key(const std::string& api_key) {
  api_key_ = api_key;
}

void Context::set_vendor_number(const std::string& vendor_number) {
  vendor_number_ = vendor_number;
}

void Context::set_security_mode(SecurityMode mode) {
  mode_ = mode;
}

void Context::set_timeout(long milliseconds) {
  if (milliseconds < 0) throw MalformedArgumentsException("Timeout can not be negative");
  timeout_ms_ = milliseconds;
}

std::string Context::username() const { return username_; }
std::string Context::password() const { return password_; }
std::string Context::base_url() const { return base_url_; }
std::string Context::api_key() const { return api_key_; }
std::string Context::vendor_number() const { return vendor_number_; }
Context::SecurityMode Context::security_mode() const { return mode_; }
long Context::timeout() const { return timeout_ms_; }

std::string Context::post(const std::string& endpoint, const parameters_type& params, long& http_code,
                          const char* accept) {
  assert(!endpoint.empty());
  return network_service_->send_request(NetworkService::POST, base_url_ + "/" + endpoint, params,
                                        user(), pass(), accept, timeout_ms_, http_code);
}

std::string Context::get(const std::string& endpoint, const parameters_type& params, long& http_code,
                         const char* accept) {
  assert(!endpoint.empty());
  return network_service_->send_request(NetworkService::GET, base_url_ + "/" + endpoint, params,
                                        user(), pass(), accept, timeout_ms_, http_code);
}

std::string Context::del(const std::string& endpoint, const parameters_type& params, long& http_code) {
  assert(!endpoint.empty());
  return network_service_->send_request(NetworkService::DEL, base_url_ + "/" + endpoint, params,
                                        user(), pass(), nullptr, timeout_ms_, http_code);
}

const std::string& Context::user() const {
  switch (mode_) {
    case BASIC_AUTHENTICATION: return username_;
    case APIKEY_IDENTIFICATION: return api_key_user;
    case ANONYMOUS_IDENTIFICATION: return no_credentials;
  }

  throw MalformedArgumentsException("Unknown authentication mode");
}

const std::string& Context::pass() const {
  switch (mode_) {
    case BASIC_AUTHENTICATION: return password_;
    case APIKEY_IDENTIFICATION: return api_key_;
    case ANONYMOUS_IDENTIFICATION: return no_credentials;
  }

  throw MalformedArgumentsException("Unknown authentication mode");
}

}
