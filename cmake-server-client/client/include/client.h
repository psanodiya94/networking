#ifndef CLIENT_H
#define CLIENT_H

#include <string>
#include <string_view>

class Client {
public:
    Client() : m_socket(-1), m_connected(false) {}
    ~Client() { disconnect(); }
    
    // Prevent copying
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    
    // Allow moving
    Client(Client&& other) noexcept 
        : m_socket(other.m_socket), m_connected(other.m_connected) {
        other.m_socket = -1;
        other.m_connected = false;
    }
    
    Client& operator=(Client&& other) noexcept {
        if (this != &other) {
            disconnect();
            m_socket = other.m_socket;
            m_connected = other.m_connected;
            other.m_socket = -1;
            other.m_connected = false;
        }
        return *this;
    }

    void connect(const std::string& host, int port);
    void disconnect();
    void sendMessage(std::string_view message);
    std::string receiveMessage();
    
    bool isConnected() const { return m_connected; }

    static constexpr int MAX_MESSAGE_SIZE = 1024;

private:
    int m_socket{-1};
    bool m_connected{false};
};

#endif // CLIENT_H