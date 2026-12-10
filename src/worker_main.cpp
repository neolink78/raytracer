#include <exception>
#include <iostream>
#include <string>

#include "worker/worker.h"

// make worker CONTROLLER=host:port GROUP=name LOGIN=login (ADR 0026).
int main(int argc, char* argv[]) {
    const char* usage = "Usage: worker <host:port> <group> <login>\n";
    if (argc != 4 || std::string(argv[2]).empty() || std::string(argv[3]).empty()) {
        std::cerr << usage;
        return 1;
    }

    Address address;
    try {
        address = parseAddress(argv[1]);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n' << usage;
        return 1;
    }

    // Never returns: a worker serves every render after it (part 03, rule 7).
    runWorker(address, argv[2], argv[3], std::cout);
    return 0;
}
