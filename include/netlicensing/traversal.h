#ifndef __TRAVERSAL_H__
#define __TRAVERSAL_H__

#include <json/json.h>
#include <cstdlib>
#include <memory>
#include <string>

#include "netlicensing/mapper.h"

namespace netlicensing {

  // A response of the wrong shape (a proxy page, a wrong base URL) must never reach jsoncpp's asserting accessors:
  // they throw Json::LogicError, which is neither RestException nor ServiceException. These helpers read what is
  // there and treat the rest as missing.

  /** The member of an object, or null if [value] is not an object or has no such member. */
  inline const Json::Value& member(const Json::Value& value, const char* name) {
    return value.isObject() ? value[name] : Json::Value::nullSingleton();
  }

  /** The text of a scalar, or an empty string for null, arrays and objects. */
  inline std::string text(const Json::Value& value) {
    return (value.isNull() || value.isArray() || value.isObject()) ? std::string() : value.asString();
  }

  /** The elements of an array, or an empty array. */
  inline const Json::Value& elements(const Json::Value& value) {
    static const Json::Value none(Json::arrayValue);
    return value.isArray() ? value : none;
  }

  inline void traverse_elements(ItemWrapper::Ptr_t& currentItem, const Json::Value& item) {
    if (!currentItem) {  // skip level if no container was provided
      return;
    }
    // extract properties from current item
    for (const Json::Value& prop : elements(member(item, "property"))) {
      currentItem->addProperty(text(member(prop, "name")), text(member(prop, "value")));
    }
    // unwind lists recursively
    for (const Json::Value& entry : elements(member(item, "list"))) {
      ItemWrapper::Ptr_t nestedItem = currentItem->createNested();
      traverse_elements(nestedItem, entry);
      currentItem->addNested(text(member(entry, "name")), nestedItem);
    }
  }

  /**
   * Parses a NetLicensing JSON response. Returns false if the text is not JSON.
   */
  inline bool parse_json(const std::string& source, Json::Value& root) {
    Json::CharReaderBuilder builder;
    std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
    std::string errors;
    return reader->parse(source.data(), source.data() + source.size(), &root, &errors) && root.isObject();
  }

  inline int paging_value(const Json::Value& items, const char* name, int fallback) {
    const Json::Value& value = member(items, name);
    if (value.isString() && !value.asString().empty()) return std::atoi(value.asCString());
    if (value.isIntegral()) return value.asInt();
    return fallback;
  }

  /**
   * Passes the messages (infos), the items and the paging information of a NetLicensing JSON
   * response to the mapper. Items whose type the mapper does not handle are skipped.
   */
  template<typename T>
  inline void traverse(T& mapper, const std::string& source) {
    Json::Value root;
    if (!parse_json(source, root)) {
      return;
    }

    for (const Json::Value& info : elements(member(member(root, "infos"), "info"))) {
      mapper.addInfo(text(member(info, "id")), text(member(info, "type")), text(member(info, "value")));
    }

    const Json::Value& items = member(root, "items");
    for (const Json::Value& item : elements(member(items, "item"))) {
      ItemWrapper::Ptr_t resultItem = mapper.createItem(text(member(item, "type")));
      if (!resultItem) continue;
      traverse_elements(resultItem, item);
      mapper.addItem(resultItem);
    }

    if (items.isObject()) {
      const int count = static_cast<int>(elements(member(items, "item")).size());
      mapper.setPageInfo(PageInfo(
          paging_value(items, "pagenumber", 0),
          paging_value(items, "itemsnumber", count),
          paging_value(items, "totalpages", 1),
          paging_value(items, "totalitems", count),
          text(member(items, "hasnext")) == "true"));
    }
  }

}  // namespace netlicensing

#endif  // __TRAVERSAL_H__
