#include "protocol/message.h"

#include <stdexcept>

// nlohmann/json is used here and in src/scenefile/ only (ADR 0021, ADR 0026).
#include <nlohmann/json.hpp>

using nlohmann::json;

static std::runtime_error wrongMessage(const std::string& what) {
    return std::runtime_error("message: " + what);
}

// The value of field, which must be a non-empty string.
static std::string requiredText(const json& message, const std::string& field) {
    if (!message.contains(field) || !message.at(field).is_string() ||
        message.at(field).get<std::string>().empty()) {
        throw wrongMessage("'" + message.at("type").get<std::string>() + "' needs '" + field +
                           "', a non-empty string");
    }
    return message.at(field).get<std::string>();
}

std::string helloMessage(const std::string& group, const std::string& login) {
    json hello = {{"type", "hello"}, {"version", 1}, {"group", group}, {"login", login}};
    return hello.dump();
}

Message parseMessage(const std::string& text) {
    json message;
    try {
        message = json::parse(text);
    } catch (const json::exception& error) {
        throw wrongMessage(std::string("not JSON: ") + error.what());
    }

    if (!message.is_object()) {
        throw wrongMessage("not a JSON object");
    }
    if (!message.contains("type") || !message.at("type").is_string()) {
        throw wrongMessage("no 'type' that is a string");
    }

    Message result;
    result.type = message.at("type").get<std::string>();
    if (result.type == "welcome") {
        result.id = requiredText(message, "id");
    } else if (result.type == "error") {
        result.reason = requiredText(message, "reason");
    } else {
        throw wrongMessage("unknown type '" + result.type + "'");
    }
    return result;
}
