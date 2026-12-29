#ifndef CLIENT_H
#define CLIENT_H

/**
 * @file client.h
 * @brief TCP client that exchanges length-prefixed messages with the server.
 */

#include <string>
#include <string_view>

/**
 * @brief Owns one TCP connection and closes it on destruction.
 *
 * Each message is a 4-byte length in network byte order, followed by the text.
 * Methods throw std::runtime_error on failure. Movable, not copyable.
 */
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

    /**
     * @brief Connects to a server.
     * @param host IPv4 address, such as "127.0.0.1". Host names are not resolved.
     * @param port TCP port of the server.
     */
    void connect(const std::string& host, int port);
    /** @brief Closes the connection. Does nothing if already closed. */
    void disconnect();
    /** @brief Sends one message of at most MAX_MESSAGE_SIZE bytes. */
    void sendMessage(std::string_view message);
    /** @brief Waits for one full message and returns it. */
    std::string receiveMessage();
    
    /** @brief Returns true until the connection is closed or the server leaves. */
    bool isConnected() const { return m_connected; }

    /// Largest message, in bytes, that either side accepts.
    static constexpr int MAX_MESSAGE_SIZE = 1024;

private:
    int m_socket{-1};  ///< Socket descriptor, or -1 when closed.
    bool m_connected{false};
};

#endif // CLIENT_H