#ifndef SERVER_H
#define SERVER_H

/**
 * @file server.h
 * @brief TCP server that exchanges length-prefixed messages with one client.
 */

#include <string>
#include <string_view>

/**
 * @brief Accepts a single client and closes the connection on destruction.
 *
 * Uses the same message format as Client. Methods throw on failure.
 * Movable, not copyable.
 */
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

    /**
     * @brief Listens on a port and blocks until one client connects.
     *
     * The listening socket is then closed, so no other client can join.
     * @param port TCP port to listen on.
     */
    void start(int port);
    /** @brief Closes the client connection. Does nothing if already closed. */
    void stop();
    /** @brief Sends one message of at most MAX_MESSAGE_SIZE bytes. Empty messages are skipped. */
    void sendMessage(std::string_view message);
    /** @brief Waits for one full message and returns it. */
    std::string receiveMessage();

    /// Largest message, in bytes, that either side accepts.
    static constexpr int MAX_MESSAGE_SIZE = 1024;

private:
    int m_socket{-1};  ///< Client socket descriptor, or -1 when closed.
};

#endif // SERVER_H