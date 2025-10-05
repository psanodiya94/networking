#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <stdexcept>
#include <iostream>

#include <client.h>

void Client::connect(const std::string& host, int port) {
    if (m_connected) {
        throw std::runtime_error("Client is already connected");
    }

    // Create socket
    m_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (m_socket < 0) {
        throw std::runtime_error("Failed to create socket: " + std::string(strerror(errno)));
    }

    // Setup server address structure
    struct sockaddr_in server_addr;
    std::memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    // Convert host address
    if (inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr) <= 0) {
        close(m_socket);
        m_socket = -1;
        throw std::runtime_error("Invalid address or address not supported: " + host);
    }

    // Connect to server
    if (::connect(m_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        close(m_socket);
        m_socket = -1;
        throw std::runtime_error("Connection failed: " + std::string(strerror(errno)));
    }

    m_connected = true;
    std::cout << "Connected to server " << host << ":" << port << std::endl;
}

void Client::disconnect() {
    if (m_socket >= 0) {
        close(m_socket);
        m_socket = -1;
        m_connected = false;
        std::cout << "Disconnected from server" << std::endl;
    }
}

void Client::sendMessage(std::string_view message) {
    if (!m_connected) {
        throw std::runtime_error("Client is not connected");
    }

    if (message.size() > MAX_MESSAGE_SIZE) {
        throw std::runtime_error("Message size exceeds maximum allowed size");
    }

    // Send message length first
    uint32_t msg_len = htonl(static_cast<uint32_t>(message.size()));
    ssize_t bytes_sent = send(m_socket, &msg_len, sizeof(msg_len), 0);
    if (bytes_sent < 0) {
        throw std::runtime_error("Failed to send message length: " + std::string(strerror(errno)));
    }

    // Send actual message
    bytes_sent = send(m_socket, message.data(), message.size(), 0);
    if (bytes_sent < 0) {
        throw std::runtime_error("Failed to send message: " + std::string(strerror(errno)));
    }

    std::cout << "Sent message: " << message << " (" << bytes_sent << " bytes)" << std::endl;
}

std::string Client::receiveMessage() {
    if (!m_connected) {
        throw std::runtime_error("Client is not connected");
    }

    // Receive message length first
    uint32_t msg_len;
    ssize_t bytes_received = recv(m_socket, &msg_len, sizeof(msg_len), MSG_WAITALL);
    if (bytes_received <= 0) {
        if (bytes_received == 0) {
            m_connected = false;
            throw std::runtime_error("Server closed connection");
        }
        throw std::runtime_error("Failed to receive message length: " + std::string(strerror(errno)));
    }

    msg_len = ntohl(msg_len);
    if (msg_len > MAX_MESSAGE_SIZE) {
        throw std::runtime_error("Received message size exceeds maximum allowed size");
    }

    // Receive actual message
    std::string message(msg_len, '\0');
    bytes_received = recv(m_socket, message.data(), msg_len, MSG_WAITALL);
    if (bytes_received <= 0) {
        if (bytes_received == 0) {
            m_connected = false;
            throw std::runtime_error("Server closed connection");
        }
        throw std::runtime_error("Failed to receive message: " + std::string(strerror(errno)));
    }

    std::cout << "Received message: " << message << " (" << bytes_received << " bytes)" << std::endl;
    return message;
}

int main(int argc, char* argv[]) {
    std::string host = "127.0.0.1";  // Default localhost
    int port = 3490;                  // Default port

    // Parse command line arguments
    if (argc >= 2) {
        host = argv[1];
    }
    if (argc >= 3) {
        try {
            port = std::stoi(argv[2]);
        } catch (const std::exception& e) {
            std::cerr << "Invalid port number: " << argv[2] << std::endl;
            return 1;
        }
    }

    std::cout << "=== TCP Client ===" << std::endl;
    std::cout << "Connecting to " << host << ":" << port << std::endl;

    try {
        Client client;
        
        // Connect to server
        client.connect(host, port);
        
        std::cout << "\nCommands:" << std::endl;
        std::cout << "  Type a message and press Enter to send" << std::endl;
        std::cout << "  Type 'quit' or 'exit' to disconnect" << std::endl;
        std::cout << "  Type 'ping' to test connection" << std::endl;
        std::cout << std::endl;

        // Main communication loop
        std::string input;
        while (client.isConnected()) {
            std::cout << "You> ";
            std::getline(std::cin, input);

            // Check for quit command
            if (input == "quit" || input == "exit") {
                std::cout << "Disconnecting..." << std::endl;
                break;
            }

            // Skip empty messages
            if (input.empty()) {
                continue;
            }

            try {
                // Send message to server
                client.sendMessage(input);

                // Receive response from server
                std::string response = client.receiveMessage();
                std::cout << "Server> " << response << std::endl;

            } catch (const std::exception& e) {
                std::cerr << "Communication error: " << e.what() << std::endl;
                break;
            }
        }

        // Disconnect from server
        client.disconnect();
        std::cout << "Client terminated successfully." << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}