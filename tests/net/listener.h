#pragma once

// A socket that listens on 127.0.0.1, on a port the system chooses: the tests play the
// controller with it, without any outside network (ADR 0026).
class Listener {
  public:
    Listener();
    ~Listener();
    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;

    int port() const;

    // Waits for the next connection, and gives its socket.
    int accept();

  private:
    int _socket;
    int _port;
};
