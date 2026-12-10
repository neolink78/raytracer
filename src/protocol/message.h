#pragma once

#include <string>

// The messages of part 03 of the RFC (ADR 0026). Part 04 will add the ones that follow welcome.

// A message received from the controller. id is set for welcome, reason for error.
struct Message {
    std::string type;
    std::string id;
    std::string reason;
};

// The first message of a worker: its group, its login, and the version 1 of the protocol.
std::string helloMessage(const std::string& group, const std::string& login);

// Reads a welcome or an error. Throws std::runtime_error on text that is not a JSON object with a
// string type, on any other type, and on a welcome or an error without its field. Fields it does
// not know are ignored.
Message parseMessage(const std::string& text);
