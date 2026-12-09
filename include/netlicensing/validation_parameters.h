#ifndef __VALIDATION_PARAMETERS_H__
#define __VALIDATION_PARAMETERS_H__

#include <map>
#include <sstream>
#include <string>

#include "netlicensing/constants.h"
#include "netlicensing/datatypes.h"

namespace netlicensing {

  class ValidationParameters {

  private:
    String_t productNumber_i;
    std::map<std::string, std::string> licenseeParameters_i;
    std::map<std::string, std::map<std::string, std::string>> parameters_i;
    bool dryRun_i = false;
    bool forOfflineUse_i = false;

  public:
    /**
    * Sets the target product
    *
    * @param productNumber
    *            optional productNumber, must be provided in case licensee auto-create is enabled
    */
    void setProductNumber(const String_t& productNumber) {
      productNumber_i = productNumber;
    }

    const String_t& getProductNumber() const {
      return productNumber_i;
    }

    const std::map<std::string, std::string>& getLicenseeProperties() const {
        return licenseeParameters_i;
    }

    void setLicenseeProperty(const String_t& key, const String_t& value) {
        licenseeParameters_i[key] = value;
    }

    /**
    * Sets the name for the new licensee
    *
    * @param licenseeName
    *            optional human-readable licensee name in case licensee will be auto-created. This parameter must not
    *            be the name, but can be used to store any other useful string information with new licensees, up to
    *            1000 characters.
    */
    void setLicenseeName(const String_t& licenseeName) {
        licenseeParameters_i[PROP_LICENSEE_NAME] = licenseeName.toString();
    }

    const String_t getLicenseeName() const {
        String_t licenseeName;

        auto it = licenseeParameters_i.find(PROP_LICENSEE_NAME);

        if (it != licenseeParameters_i.end()) {
            licenseeName = (String_t)it->second;
        }

        return licenseeName;
    }

    /**
    * Sets the licensee secret
    *
    * @param licenseeSecret
    *            licensee secret stored on the client side. Refer to Licensee Secret documentation for details.
    */
    [[deprecated("use NodeLocked licensing model instead")]]
    void setLicenseeSecret(const String_t& licenseeSecret) {
        licenseeParameters_i[PROP_LICENSEE_SECRET] = licenseeSecret.toString();
    }

    [[deprecated("use NodeLocked licensing model instead")]]
    const String_t getLicenseeSecret() const {
        String_t licenseeSecret;

        auto it = licenseeParameters_i.find(PROP_LICENSEE_SECRET);

        if (it != licenseeParameters_i.end()) {
            licenseeSecret = (String_t)it->second;
        }

        return licenseeSecret;
    }

    /**
    * Runs the validation without saving changes, for example without recording a pay-per-use
    * or checking out a floating session.
    */
    void setDryRun(bool dryRun) {
      dryRun_i = dryRun;
    }

    bool isDryRun() const {
      return dryRun_i;
    }

    /**
    * Asks for a response prepared for offline validation. Use it with
    * LicenseeService::retrieveValidationFile and an API key that has a private key, so that the
    * file is signed.
    */
    void setForOfflineUse(bool forOfflineUse) {
      forOfflineUse_i = forOfflineUse;
    }

    bool isForOfflineUse() const {
      return forOfflineUse_i;
    }

    const std::map<std::string, std::map<std::string, std::string>>& getParameters() const {
      return parameters_i;
    }

    void setProductModuleValidationParameters(const String_t& productModuleNumber, const String_t& productModuleKey, const String_t& productModuleValue) {
      parameters_i[productModuleNumber][productModuleKey] = productModuleValue;
    }
  };
}

#endif //__VALIDATION_PARAMETERS_H__
