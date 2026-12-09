#ifndef __TRAVERSAL_H__
#define __TRAVERSAL_H__

#include <json/json.h>
#include <cstdlib>
#include <memory>
#include <string>

#include "netlicensing/mapper.h"

namespace netlicensing {

  inline void traverse_elements(ItemWrapper::Ptr_t& currentItem, const Json::Value& item) {
    if (!currentItem) {  // skip level if no container was provided
      return;
    }
    // extract properties from current item
    const Json::Value& props = item["property"];
    for (const Json::Value& prop : props) {
      currentItem->addProperty(prop["name"].asString(), prop["value"].asString());
    }
    // unwind lists recursively
    const Json::Value& list = item["list"];
    for (const Json::Value& entry : list) {
      ItemWrapper::Ptr_t nestedItem = currentItem->createNested();
      traverse_elements(nestedItem, entry);
      currentItem->addNested(entry["name"].asString(), nestedItem);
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
    const Json::Value& value = items[name];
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

    const Json::Value& infos = root["infos"]["info"];
    for (const Json::Value& info : infos) {
      mapper.addInfo(info["id"].asString(), info["type"].asString(), info["value"].asString());
    }

    const Json::Value& items = root["items"];
    for (const Json::Value& item : items["item"]) {
      ItemWrapper::Ptr_t resultItem = mapper.createItem(item["type"].asString());
      if (!resultItem) continue;
      traverse_elements(resultItem, item);
      mapper.addItem(resultItem);
    }

    if (items.isObject()) {
      const int count = static_cast<int>(items["item"].size());
      mapper.setPageInfo(PageInfo(
          paging_value(items, "pagenumber", 0),
          paging_value(items, "itemsnumber", count),
          paging_value(items, "totalpages", 1),
          paging_value(items, "totalitems", count),
          items["hasnext"].asString() == "true"));
    }
  }

}  // namespace netlicensing

#endif  // __TRAVERSAL_H__
