#ifndef __SERVICE_HPP__
#define __SERVICE_HPP__

#include <cctype>
#include <list>
#include <string>

#include "netlicensing/constants.h"
#include "netlicensing/context.h"
#include "netlicensing/exception.h"
#include "netlicensing/mapper.h"
#include "netlicensing/traversal.h"

// Building blocks of the services in netlicensing.h: one request, the response passed to a mapper,
// and a RestException if NetLicensing reports an error.

namespace netlicensing {

template<class T> std::string endpoint();
template<> inline std::string endpoint<Product>() { return std::string(PRODUCT_ENDPOINT_PATH); }
template<> inline std::string endpoint<ProductModule>() { return std::string(PRODUCT_MODULE_ENDPOINT_PATH); }
template<> inline std::string endpoint<LicenseTemplate>() { return std::string(LICENSE_TEMPLATE_ENDPOINT_PATH); }
template<> inline std::string endpoint<Licensee>() { return std::string(LICENSEE_ENDPOINT_PATH); }
template<> inline std::string endpoint<License>() { return std::string(LICENSE_ENDPOINT_PATH); }
template<> inline std::string endpoint<PaymentMethod>() { return std::string(PAYMENT_METHOD_ENDPOINT_PATH); }
template<> inline std::string endpoint<Token>() { return std::string(TOKEN_ENDPOINT_PATH); }
template<> inline std::string endpoint<Transaction>() { return std::string(TRANSACTION_ENDPOINT_PATH); }
template<> inline std::string endpoint<Country>() { return std::string(UTILITY_ENDPOINT_PATH) + "/" +std::string(ENDPOINT_PATH_COUNTRIES); }
template<> inline std::string endpoint<LicensingModel>() { return std::string(UTILITY_ENDPOINT_PATH) + "/" + std::string(ENDPOINT_PATH_LICENSING_MODELS); }
template<> inline std::string endpoint<LicenseType>() { return std::string(UTILITY_ENDPOINT_PATH) + "/" + std::string(ENDPOINT_PATH_LICENSE_TYPES); }
template<> inline std::string endpoint<Bundle>() { return std::string(BUNDLE_ENDPOINT_PATH); }
template<> inline std::string endpoint<Notification>() { return std::string(NOTIFICATION_ENDPOINT_PATH); }

/** Collects only the messages (infos) of a response. */
class InfoMapper : public MapperBase {
 public:
  ItemWrapper::Ptr_t createItem(const std::string&) { return ItemWrapper::Ptr_t(); }
  void addItem(const ItemWrapper::Ptr_t&) {}
};

/**
 * Reads the messages of an XML response: <info id="..." type="...">text</info>, with any namespace
 * prefix. Used for the calls that ask for XML or HTML instead of JSON.
 */
inline std::list<Info> xml_infos(const std::string& body) {
  std::list<Info> infos;
  size_t pos = 0;
  while ((pos = body.find("info ", pos)) != std::string::npos) {
    const size_t tagStart = body.rfind('<', pos);
    const size_t tagEnd = body.find('>', pos);
    if (tagStart == std::string::npos || tagEnd == std::string::npos ||
        body.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:", tagStart + 1) != pos + 4) {
      pos += 5;
      continue;
    }
    const std::string tag = body.substr(tagStart, tagEnd - tagStart);
    auto attribute = [&tag](const std::string& name) {
      const size_t start = tag.find(" " + name + "=\"");
      if (start == std::string::npos) return std::string();
      const size_t valueStart = start + name.size() + 3;
      const size_t valueEnd = tag.find('"', valueStart);
      return valueEnd == std::string::npos ? std::string() : tag.substr(valueStart, valueEnd - valueStart);
    };
    const size_t textEnd = body.find('<', tagEnd);
    std::string type = attribute("type");
    for (char& c : type) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    infos.push_back(Info(attribute("id"), type,
                         textEnd == std::string::npos ? std::string() : body.substr(tagEnd + 1, textEnd - tagEnd - 1)));
    pos = tagEnd;
  }
  return infos;
}

/** Throws RestException unless http_code is 200 or 204. The response body supplies the details. */
inline void check_response(long http_code, const std::string& body) {
  if (http_code == 200 || http_code == 204) return;
  InfoMapper infos;
  traverse(infos, body);
  throw RestException(infos.getInfos().empty() ? xml_infos(body) : infos.getInfos(), static_cast<int>(http_code));
}

/** Passes the response to the mapper, then throws RestException if the request failed. */
template<typename M>
void map_response(M& mapper, long http_code, const std::string& body) {
  traverse(mapper, body);
  if (http_code != 200 && http_code != 204) {
    throw RestException(mapper.getInfos(), static_cast<int>(http_code));
  }
}

/** The single item of a get, create or update response. */
template<typename T>
T single_item(const StandardMapper<T>& mapper) {
  if (mapper.getItems().empty()) {
    throw RestException(mapper.getInfos(), 200);
  }
  return mapper.getItems().front();
}

template<typename M>
void getEntity(Context& ctx, M& mapper, const std::string& number) {
  long http_code = 0;
  std::string res = ctx.get(endpoint<typename M::Item_t>() + "/" + escape_string(number), parameters_type(), http_code);
  map_response(mapper, http_code, res);
}

template<typename T>
void del(Context& ctx, const std::string& number, bool force_cascade) {
  parameters_type params;
  if (force_cascade) {
    params.push_back(std::make_pair(CASCADE, "true"));
  }

  long http_code = 0;
  std::string res = ctx.del(endpoint<T>() + "/" + escape_string(number), params, http_code);
  check_response(http_code, res);
}

template<typename M, typename T>
void update_create(Context& ctx, M& mapper, const std::string& number, const T& value,
                   const parameters_type& extra = parameters_type()) {
  long http_code = 0;
  std::string ep = endpoint<T>() + (number.empty()?"":("/" + escape_string(number)));
  parameters_type params = toParametersList(value);
  params.insert(params.end(), extra.begin(), extra.end());
  std::string res = ctx.post(ep, params, http_code);
  map_response(mapper, http_code, res);
}

template<typename M>
void get(Context& ctx, M& mapper, const std::string& number) {
  return getEntity(ctx, mapper, number);
}

template<typename M, typename T>
void update(Context& ctx, M& mapper, const std::string& number, const T& value) {
  return update_create(ctx, mapper, number, value);
}

template<typename M, typename T>
void create(Context& ctx, M& mapper, const T& value) {
  return update_create(ctx, mapper, std::string(), value);
}

template<typename M>
void list(Context& ctx, M& mapper, const std::string& filter) {
  parameters_type params;
  if (!filter.empty()) {
    params.push_back(std::make_pair(FILTER, filter));
  }

  long http_code = 0;
  std::string res = ctx.get(endpoint<typename M::Item_t>(), params, http_code);
  map_response(mapper, http_code, res);
}

}

#endif //__SERVICE_HPP__
