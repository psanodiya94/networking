#include <iostream>
#include <string>
#include <cstring>
#include <memory>
#include <array>
#include <stdexcept>
#include <system_error>
#include <string_view>
#include <thread>
#include <chrono>

#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>

#include "server.h"

class SocketException : public std::runtime_error {
public:
    explicit SocketException(const std::string& message) 
        : std::runtime_error(message) {}
};

// Helper function to get client IP address
std::string getClientIP(const sockaddr_storage& addr) {
    char ipstr[INET6_ADDRSTRLEN];
    
    if (addr.ss_family == AF_INET) {
        auto* s = reinterpret_cast<const sockaddr_in*>(&addr);
        inet_ntop(AF_INET, &s->sin_addr, ipstr, sizeof(ipstr));
    } else {
        auto* s = reinterpret_cast<const sockaddr_in6*>(&addr);
        inet_ntop(AF_INET6, &s->sin6_addr, ipstr, sizeof(ipstr));
    }
    
    return std::string(ipstr);
}

void Server::start(int port) {
    std::cout << "=== TCP Server ===" << std::endl;
    std::cout << "Starting server on port " << port << "..." << std::endl;
    
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    addrinfo* servinfo_ptr{nullptr};
    const auto portStr = std::to_string(port);

    auto cleanup_servinfo = [](addrinfo* ptr) {
        if (ptr) {
            freeaddrinfo(ptr);
        }
    };
    
    int status = getaddrinfo(nullptr, portStr.c_str(), &hints, &servinfo_ptr);
    if (status != 0) {
        throw SocketException("getaddrinfo error: " + std::string(gai_strerror(status)));
    }
    
    std::unique_ptr<addrinfo, decltype(cleanup_servinfo)> servinfo(servinfo_ptr, cleanup_servinfo);

    // Create socket
    int sockfd = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    if (sockfd == -1) {
        throw SocketException("Socket creation failed: " + std::string(std::strerror(errno)));
    }

    // Set socket options to reuse address
    int yes = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
        close(sockfd);
        throw SocketException("setsockopt failed: " + std::string(std::strerror(errno)));
    }

    // Bind socket
    if (bind(sockfd, servinfo->ai_addr, servinfo->ai_addrlen) == -1) {
        close(sockfd);
        throw SocketException("Bind failed: " + std::string(std::strerror(errno)));
    }

    // Listen
    if (listen(sockfd, SOMAXCONN) == -1) {
        close(sockfd);
        throw SocketException("Listen failed: " + std::string(std::strerror(errno)));
    }

    std::cout << "✓ Server is listening on port " << port << std::endl;
    std::cout << "Waiting for client connection..." << std::endl;

    // Accept connection
    sockaddr_storage their_addr{};
    socklen_t addr_size = sizeof(their_addr);
    int new_fd = accept(sockfd, reinterpret_cast<sockaddr*>(&their_addr), &addr_size);
    
    if (new_fd == -1) {
        close(sockfd);
        throw SocketException("Accept failed: " + std::string(std::strerror(errno)));
    }

    std::string client_ip = getClientIP(their_addr);
    std::cout << "✓ Client connected from: " << client_ip << std::endl;
    std::cout << "\nReady to communicate!\n" << std::endl;

    m_socket = new_fd;
    close(sockfd);  // Close listening socket, we only handle one client
}

void Server::stop() {
    if (m_socket != -1) {
        std::cout << "\nClosing connection..." << std::endl;
        close(m_socket);
        m_socket = -1;
    }
}

void Server::sendMessage(std::string_view message) {
    if (m_socket == -1) {
        throw SocketException("Socket not connected");
    }
    
    if (message.empty()) {
        return;  // Don't send empty messages
    }

    if (message.size() > MAX_MESSAGE_SIZE) {
        throw SocketException("Message too large");
    }

    // Send message length first (protocol matching Client)
    uint32_t msg_len = htonl(static_cast<uint32_t>(message.size()));
    if (send(m_socket, &msg_len, sizeof(msg_len), 0) == -1) {
        throw SocketException("Send length failed: " + std::string(std::strerror(errno)));
    }

    // Send actual message
    ssize_t bytes_sent = send(m_socket, message.data(), message.size(), 0);
    if (bytes_sent == -1) {
        throw SocketException("Send failed: " + std::string(std::strerror(errno)));
    }
    
    std::cout << "Sent " << bytes_sent << " bytes" << std::endl;
}

std::string Server::receiveMessage() {
    if (m_socket == -1) {
        throw SocketException("Socket not connected");
    }

    // Receive message length first
    uint32_t msg_len;
    ssize_t bytes_received = recv(m_socket, &msg_len, sizeof(msg_len), MSG_WAITALL);
    
    if (bytes_received == 0) {
        throw SocketException("Client disconnected");
    }
    
    if (bytes_received == -1) {
        throw SocketException("Receive length failed: " + std::string(std::strerror(errno)));
    }

    msg_len = ntohl(msg_len);
    
    if (msg_len > MAX_MESSAGE_SIZE) {
        throw SocketException("Message too large");
    }

    // Receive actual message
    std::string message(msg_len, '\0');
    bytes_received = recv(m_socket, message.data(), msg_len, MSG_WAITALL);
    
    if (bytes_received == 0) {
        throw SocketException("Client disconnected");
    }
    
    if (bytes_received == -1) {
        throw SocketException("Receive failed: " + std::string(std::strerror(errno)));
    }

    std::cout << "Received " << bytes_received << " bytes" << std::endl;
    return message;
}

int main(int argc, char* argv[]) {
    int port = 3490;  // Default port
    
    // Parse command line arguments
    if (argc >= 2) {
        try {
            port = std::stoi(argv[1]);
            if (port < 1024 || port > 65535) {
                std::cerr << "Warning: Port should be between 1024-65535" << std::endl;
            }
        } catch (const std::exception& e) {
            std::cerr << "Invalid port number: " << argv[1] << std::endl;
            return 1;
        }
    }

    try {
        Server server;
        server.start(port);

        std::cout << "Commands:" << std::endl;
        std::cout << "  Server will echo back all messages" << std::endl;
        std::cout << "  Client can type 'quit' to disconnect" << std::endl;
        std::cout << "  Press Ctrl+C to stop server\n" << std::endl;

        // Communication loop
        while (true) {
            try {
                // Receive message from client
                auto message = server.receiveMessage();
                std::cout << "Client> " << message << std::endl;
                
                // Check for exit command
                if (message == "exit" || message == "quit") {
                    std::cout << "Client requested disconnect." << std::endl;
                    
                    // Send acknowledgment
                    server.sendMessage("Server: Goodbye!");
                    break;
                }

                // Process special commands
                std::string response;
                if (message == "ping") {
                    response = "pong";
                } else if (message == "time") {
                    auto now = std::chrono::system_clock::now();
                    auto time = std::chrono::system_clock::to_time_t(now);
                    response = "Server time: " + std::string(std::ctime(&time));
                    response.pop_back();  // Remove newline
                } else if (message == "help") {
                    response = "Available commands: ping, time, help, quit";
                } else {
                    // Echo back the message with prefix
                    response = "Echo: " + message;
                }

                // Send response to client
                std::cout << "Server> " << response << std::endl;
                server.sendMessage(response);
                
            } catch (const SocketException& e) {
                std::cerr << "Communication error: " << e.what() << std::endl;
                break;
            }
        }

        server.stop();
        std::cout << "Server shut down successfully." << std::endl;
        
    } catch (const SocketException& e) {
        std::cerr << "Server error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}