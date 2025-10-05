#ifndef SERVER_H
#define SERVER_H

#include <string>
#include <string_view>

class Server {
public:
    Server() : m_socket(-1) {}
    ~Server() { stop(); }
    
    // Prevent copying
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;
    
    // Allow moving
    Server(Server&& other) noexcept : m_socket(other.m_socket) {
        other.m_socket = -1;
    }
    Server& operator=(Server&& other) noexcept {
        if (this != &other) {
            stop();
            m_socket = other.m_socket;
            other.m_socket = -1;
        }
        return *this;
    }

    void start(int port);
    void stop();
    void sendMessage(std::string_view message);
    std::string receiveMessage();

    static constexpr int MAX_MESSAGE_SIZE = 1024;

private:
    int m_socket{-1};
};

#endif // SERVER_H