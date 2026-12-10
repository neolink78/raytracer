#pragma once

#include <ostream>
#include <string>

#include "net/connection.h"

// The worker of part 03 of the RFC (ADR 0026): it connects to the controller, says hello, waits,
// and connects again whenever the connection ends.

struct Address {
    std::string host;
    int port = 0;
};

// Reads "host:port". The port is after the last colon, from 1 to 65535. Throws
// std::runtime_error on anything else.
Address parseAddress(const std::string& text);

// One session on an open connection: sends hello, then reads the controller's messages. Returns
// after an error from the controller; throws when the connection fails or a message is wrong.
void serveOnce(Connection& connection, const std::string& group, const std::string& login,
               std::ostream& log);

// Connects, serves, waits 1 second, and again, for ever: a worker never stops (part 03, rule 7).
void runWorker(const Address& address, const std::string& group, const std::string& login,
               std::ostream& log);
