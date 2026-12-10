#include "worker/worker.h"

#include <chrono>
#include <exception>
#include <stdexcept>
#include <thread>

#include "protocol/frame.h"
#include "protocol/message.h"

Address parseAddress(const std::string& text) {
    std::size_t colon = text.rfind(':');
    if (colon == std::string::npos || colon == 0) {
        throw std::runtime_error("the controller's address must be host:port, not '" + text + "'");
    }

    std::string host = text.substr(0, colon);
    std::string port = text.substr(colon + 1);
    // At most 5 digits, so that the number fits before it is checked.
    bool digits = !port.empty() && port.size() <= 5;
    for (char c : port) {
        if (c < '0' || c > '9') {
            digits = false;
        }
    }
    if (!digits || std::stoi(port) < 1 || std::stoi(port) > 65535) {
        throw std::runtime_error("the port must be a number from 1 to 65535, not '" + port + "'");
    }
    return Address{host, std::stoi(port)};
}

void serveOnce(Connection& connection, const std::string& group, const std::string& login,
               std::ostream& log) {
    // hello goes first, without waiting: the gateway may hold the connection (part 03, rule 3).
    sendFrame(connection, helloMessage(group, login));

    // No time limit: the gateway holds a worker until a controller starts (part 03, rule 6).
    while (true) {
        Message message = parseMessage(receiveFrame(connection));
        if (message.type == "welcome") {
            log << "welcome, id " << message.id << std::endl;
        } else if (message.type == "error") {
            log << "error from the controller: " << message.reason << std::endl;
            return;
        }
    }
}

void runWorker(const Address& address, const std::string& group, const std::string& login,
               std::ostream& log) {
    while (true) {
        try {
            log << "connecting to " << address.host << ':' << address.port << std::endl;
            Connection connection(address.host, address.port);
            serveOnce(connection, group, login, log);
        } catch (const std::exception& error) {
            log << "connection lost: " << error.what() << std::endl;
        }
        // The connection is closed here; wait before the next one (part 03, rule 7).
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
