#ifndef __NOTIFICATION_H__
#define __NOTIFICATION_H__

#include <list>
#include <sstream>

#include "netlicensing/constants.h"
#include "netlicensing/entity.h"

namespace netlicensing {

  /**
   * Webhook that NetLicensing calls when one of the selected events happens.
   * See https://netlicensing.io/wiki/notifications
   */
  class Notification : public BaseEntity {
  private:
    String_t name_i;
    std::list<String_t> events_i;
    String_t protocol_i;
    String_t endpoint_i;
    String_t payload_i;

  public:
    Notification() : protocol_i(NOTIFICATION_PROTOCOL_WEBHOOK) { }

    void setName(const String_t& name) {
      name_i = name;
    }

    const String_t& getName() const {
      return name_i;
    }

    /** Events that trigger the notification, see the NOTIFICATION_EVENT_ constants. */
    void setEvents(const std::list<String_t>& events) {
      events_i = events;
    }

    const std::list<String_t>& getEvents() const {
      return events_i;
    }

    void addEvent(const String_t& event) {
      events_i.push_back(event);
    }

    /** Delivery protocol. NOTIFICATION_PROTOCOL_WEBHOOK, the only one, is the default. */
    void setProtocol(const String_t& protocol) {
      protocol_i = protocol;
    }

    const String_t& getProtocol() const {
      return protocol_i;
    }

    /** URL that receives the webhook. */
    void setEndpoint(const String_t& endpoint) {
      endpoint_i = endpoint;
    }

    const String_t& getEndpoint() const {
      return endpoint_i;
    }

    /** Custom payload sent with the webhook. */
    void setPayload(const String_t& payload) {
      payload_i = payload;
    }

    const String_t& getPayload() const {
      return payload_i;
    }

    std::string toString() const {
      std::stringstream ss;
      ss << "Notification [";
      ss << NUMBER << ": " << getNumber().toString() << ", ";
      ss << ACTIVE << ": " << getActive().toString() << ", ";
      ss << NAME << ": " << getName().toString() << ", ";
      ss << NOTIFICATION_EVENTS << ": " << join(events_i, ",") << ", ";
      ss << NOTIFICATION_PROTOCOL << ": " << getProtocol().toString() << ", ";
      ss << NOTIFICATION_ENDPOINT << ": " << getEndpoint().toString() << ", ";
      ss << NOTIFICATION_PAYLOAD << ": " << getPayload().toString();

      for (const auto& pair : getProperties()) {
        ss << ", " << pair.first << ": " << pair.second.toString();
      }

      ss << "]";
      return ss.str();
    }
  };

}

#endif // __NOTIFICATION_H__
