#ifndef NETLICENSING_TESTS_SUPPORT_H
#define NETLICENSING_TESTS_SUPPORT_H

// Test helpers: fixture files, NetLicensing JSON responses and a local HTTP server that plays
// NetLicensing, so the services can be tested end to end without the network.

#include <httplib.h>

#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace test {

inline std::string readFixture(const std::string& name) {
  std::ifstream file(std::string(NETLICENSING_TEST_DATA_DIR) + "/" + name, std::ios::binary);
  if (!file) throw std::runtime_error("missing fixture " + name);
  std::ostringstream content;
  content << file.rdbuf();
  return content.str();
}

inline std::string quote(const std::string& value) {
  std::string out = "\"";
  for (char c : value) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out + "\"";
}

using Properties = std::vector<std::pair<std::string, std::string>>;

/** JSON of one item: {"type": ..., "property": [...], "list": [...]}. lists are JSON texts. */
inline std::string item(const std::string& type, const Properties& properties,
                        const std::vector<std::string>& lists = {}) {
  std::string json = "{\"type\":" + quote(type) + ",\"property\":[";
  for (size_t i = 0; i < properties.size(); ++i) {
    if (i) json += ",";
    json += "{\"name\":" + quote(properties[i].first) + ",\"value\":" + quote(properties[i].second) + "}";
  }
  json += "],\"list\":[";
  for (size_t i = 0; i < lists.size(); ++i) {
    if (i) json += ",";
    json += lists[i];
  }
  return json + "]}";
}

/** JSON of a nested list: {"name": ..., "property": [...], "list": [...]} */
inline std::string list(const std::string& name, const Properties& properties,
                        const std::vector<std::string>& lists = {}) {
  std::string json = item("", properties, lists);
  return "{\"name\":" + quote(name) + json.substr(json.find(",\"property\""));
}

/** A complete NetLicensing response. paging is the extra JSON of "items", for example ,"pagenumber":"0" */
inline std::string envelope(const std::vector<std::string>& items, const std::string& paging = "",
                            const std::string& ttl = "") {
  std::string json = "{\"signature\":null,\"infos\":{\"info\":[]},\"items\":{\"item\":[";
  for (size_t i = 0; i < items.size(); ++i) {
    if (i) json += ",";
    json += items[i];
  }
  json += "]" + paging + "}";
  if (!ttl.empty()) json += ",\"ttl\":" + quote(ttl);
  return json + "}";
}

inline std::string errorEnvelope(const std::string& id, const std::string& message) {
  return "{\"signature\":null,\"infos\":{\"info\":[{\"value\":" + quote(message) + ",\"id\":" + quote(id) +
         ",\"type\":\"ERROR\"}]},\"items\":null}";
}

inline std::string percentDecode(const std::string& value) {
  std::string out;
  for (size_t i = 0; i < value.size(); ++i) {
    if (value[i] == '%' && i + 2 < value.size()) {
      out += static_cast<char>(std::stoi(value.substr(i + 1, 2), nullptr, 16));
      i += 2;
    } else if (value[i] == '+') {
      out += ' ';
    } else {
      out += value[i];
    }
  }
  return out;
}

using Form = std::vector<std::pair<std::string, std::string>>;

/** Decodes name=value&name=value, keeping order and repeated names. */
inline Form decodeForm(const std::string& encoded) {
  Form form;
  std::istringstream stream(encoded);
  std::string pair;
  while (std::getline(stream, pair, '&')) {
    if (pair.empty()) continue;
    size_t eq = pair.find('=');
    form.emplace_back(percentDecode(pair.substr(0, eq)),
                      eq == std::string::npos ? "" : percentDecode(pair.substr(eq + 1)));
  }
  return form;
}

/** First value of a form field, or "<missing>". */
inline std::string field(const Form& form, const std::string& name) {
  for (const auto& entry : form) {
    if (entry.first == name) return entry.second;
  }
  return "<missing>";
}

inline bool has(const Form& form, const std::string& name) {
  return field(form, name) != "<missing>";
}

struct Request {
  std::string method;
  std::string path;     // without the query, still encoded
  std::string rawQuery; // still encoded
  std::string body;
  std::string authorization;
  std::string accept;
  std::string contentType;

  Form query() const { return decodeForm(rawQuery); }
  Form form() const { return decodeForm(body); }
};

struct Reply {
  int status = 200;
  std::string body;
  std::string contentType = "application/json";
};

/**
 * Local HTTP server. Answers "METHOD /path" with the reply set by on(), records each request.
 * Requests without a reply get 404.
 */
class FakeServer {
 public:
  FakeServer() {
    auto handler = [this](const httplib::Request& req, httplib::Response& res) { handle(req, res); };
    server_.Get(".*", handler);
    server_.Post(".*", handler);
    server_.Delete(".*", handler);
    port_ = server_.bind_to_any_port("127.0.0.1");
    if (port_ <= 0) throw std::runtime_error("could not start the fake server");
    thread_ = std::thread([this] { server_.listen_after_bind(); });
    server_.wait_until_ready();
  }

  ~FakeServer() {
    server_.stop();
    thread_.join();
  }

  std::string baseUrl() const {
    return "http://127.0.0.1:" + std::to_string(port_) + "/core/v2/rest";
  }

  void on(const std::string& method, const std::string& path, const Reply& reply) {
    std::lock_guard<std::mutex> lock(mutex_);
    replies_[method + " /core/v2/rest/" + path] = reply;
  }

  void on(const std::string& method, const std::string& path, const std::string& json, int status = 200) {
    Reply reply;
    reply.status = status;
    reply.body = json;
    on(method, path, reply);
  }

  std::vector<Request> requests() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return requests_;
  }

  Request last() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (requests_.empty()) throw std::runtime_error("no request received");
    return requests_.back();
  }

 private:
  void handle(const httplib::Request& req, httplib::Response& res) {
    Request recorded;
    recorded.method = req.method;
    size_t question = req.target.find('?');
    recorded.path = req.target.substr(0, question);
    recorded.rawQuery = question == std::string::npos ? "" : req.target.substr(question + 1);
    recorded.body = req.body;
    recorded.authorization = req.get_header_value("Authorization");
    recorded.accept = req.get_header_value("Accept");
    recorded.contentType = req.get_header_value("Content-Type");

    std::lock_guard<std::mutex> lock(mutex_);
    requests_.push_back(recorded);
    auto reply = replies_.find(recorded.method + " " + recorded.path);
    if (reply == replies_.end()) {
      res.status = 404;
      res.set_content("no reply for " + recorded.method + " " + recorded.path, "text/plain");
      return;
    }
    res.status = reply->second.status;
    if (!reply->second.body.empty()) res.set_content(reply->second.body, reply->second.contentType);
  }

  httplib::Server server_;
  std::thread thread_;
  int port_ = 0;
  mutable std::mutex mutex_;
  std::map<std::string, Reply> replies_;
  std::vector<Request> requests_;
};

}  // namespace test

#endif  // NETLICENSING_TESTS_SUPPORT_H
