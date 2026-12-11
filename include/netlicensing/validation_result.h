#ifndef __VALIDATION_RESULT_H__
#define __VALIDATION_RESULT_H__

#include <ctime>
#include <map>
#include <memory>
#include <string>

namespace netlicensing {

/**
 * A value of a validation: a text, or a group of named values that can contain further groups.
 */
class Composition {
  std::shared_ptr<std::string> value_i;
  std::map<std::string, Composition> properties_i;

public:
  Composition() : value_i() { }
  Composition(const std::string& value) : value_i(std::make_shared<std::string>(value)) { }

  std::shared_ptr<std::string> getValue() const { return value_i; }

  const std::map<std::string, Composition>& getProperties() const {
    return properties_i;
  }

  void put(const std::string& name, const std::string& value) {
    properties_i.insert(std::make_pair(name, Composition(value)));
  }

  void put(const std::string& name, const Composition& value) {
    properties_i.insert(std::make_pair(name, value));
  }

  std::shared_ptr<std::string> get(const std::string& name) const {
    auto prop = properties_i.find(name);
    if (prop == properties_i.end()) {
      return std::shared_ptr<std::string>();
    }
    return prop->second.getValue();
  }

  std::string toString() const;
};


/*
* The result of a validation: the values returned for each product module, by module number.
*/
class ValidationResult {
  std::map<std::string, Composition> validations_i;
  time_t ttl = 0;

public:
  ValidationResult() { }


  const std::map<std::string, Composition>& getValidations() const {
    return validations_i;
  }

  /**
   * Time until which the result may be cached, as seconds since the epoch (UTC).
   * 0 if the response had no ttl.
   */
  const time_t& getTtl() const {
    return ttl;
  }

  void setTtl(const time_t& resTtl) {
    ttl = resTtl;
  }

  const Composition& getProductModuleValidation(const std::string& productModuleNumber) const {
    static Composition empty;
    auto validation = validations_i.find(productModuleNumber);
    if (validation == validations_i.end()) {
      return empty;
    }
    return validation->second;
  }

  void setProductModuleValidation(const std::string& productModuleNumber,
                                  const Composition& productModuleValidation) {
    validations_i.insert(std::make_pair(productModuleNumber, productModuleValidation));
  }

  std::string toString() const;
};

}

#endif  // __VALIDATION_RESULT_H__
