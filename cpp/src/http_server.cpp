#include "http_server.h"
#include "logging.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <sstream>

HTTPServer::HTTPServer(int port, const std::string& host)
    : port(port), host(host), running(false), serverSocket(-1) {
}

HTTPServer::~HTTPServer() {
    stop();
}

bool HTTPServer::start() {
    if (running) {
        return true;
    }

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        LOG_ERROR("Failed to create socket");
        return false;
    }

    // Set socket options
    int opt = 1;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        LOG_ERROR("Failed to set socket options");
        close(serverSocket);
        return false;
    }

    // Bind socket
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &addr.sin_addr);

    if (bind(serverSocket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG_ERROR("Failed to bind socket to port " + std::to_string(port));
        close(serverSocket);
        return false;
    }

    // Listen for connections
    if (listen(serverSocket, 5) < 0) {
        LOG_ERROR("Failed to listen on socket");
        close(serverSocket);
        return false;
    }

    running = true;
    serverThread = std::thread(&HTTPServer::serverLoop, this);

    LOG_INFO("HTTP server started on " + host + ":" + std::to_string(port));
    return true;
}

void HTTPServer::stop() {
    if (!running) {
        return;
    }

    running = false;

    if (serverSocket >= 0) {
        close(serverSocket);
        serverSocket = -1;
    }

    if (serverThread.joinable()) {
        serverThread.join();
    }

    LOG_INFO("HTTP server stopped");
}

void HTTPServer::registerHandler(const std::string& path, RequestHandler handler) {
    handlers[path] = handler;
    LOG_DEBUG("Registered handler for path: " + path);
}

void HTTPServer::setFrameGenerator(FrameGenerator generator) {
    frameGenerator = generator;
}

bool HTTPServer::isRunning() const {
    return running;
}

void HTTPServer::serverLoop() {
    while (running) {
        struct sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);

        int clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddr, &clientAddrLen);
        if (clientSocket < 0) {
            if (running) {
                LOG_WARNING("Accept failed");
            }
            continue;
        }

        // Handle client in thread (optional, could also handle synchronously)
        handleClient(clientSocket);
    }
}

void HTTPServer::handleClient(int clientSocket) {
    char buffer[4096];
    ssize_t received = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    if (received <= 0) {
        close(clientSocket);
        return;
    }

    buffer[received] = '\0';
    std::string request(buffer);

    std::string method, path;
    std::map<std::string, std::string> headers;
    std::string body;

    parseRequest(request, method, path, headers, body);

    // Handle stream endpoint
    if (path == "/stream" && method == "GET") {
        if (frameGenerator) {
            std::string response = buildStreamResponse(frameGenerator);
            send(clientSocket, response.c_str(), response.length(), 0);
        }
    }
    // Handle registered handlers
    else {
        auto it = handlers.find(path);
        if (it != handlers.end()) {
            std::string responseBody = it->second(path, method, body);
            std::string response = buildResponse(200, "application/json", responseBody);
            send(clientSocket, response.c_str(), response.length(), 0);
        } else {
            std::string response = buildResponse(404, "text/plain", "Not Found");
            send(clientSocket, response.c_str(), response.length(), 0);
        }
    }

    close(clientSocket);
}

void HTTPServer::parseRequest(const std::string& request,
                              std::string& method, std::string& path,
                              std::map<std::string, std::string>& headers,
                              std::string& body) {
    std::istringstream iss(request);
    std::string line;

    // Parse request line
    if (std::getline(iss, line)) {
        std::istringstream lineStream(line);
        lineStream >> method >> path;
    }

    // Parse headers
    while (std::getline(iss, line) && line != "\r" && !line.empty()) {
        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string key = line.substr(0, colonPos);
            std::string value = line.substr(colonPos + 2);
            if (!value.empty() && value.back() == '\r') {
                value.pop_back();
            }
            headers[key] = value;
        }
    }

    // Parse body
    std::getline(iss, body);
}

std::string HTTPServer::buildResponse(int statusCode, const std::string& contentType,
                                      const std::string& body) {
    std::ostringstream response;

    std::string statusText;
    switch (statusCode) {
        case 200: statusText = "OK"; break;
        case 404: statusText = "Not Found"; break;
        case 500: statusText = "Internal Server Error"; break;
        default: statusText = "Unknown"; break;
    }

    response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
    response << "Content-Type: " << contentType << "\r\n";
    response << "Content-Length: " << body.length() << "\r\n";
    response << "Connection: close\r\n";
    response << "\r\n";
    response << body;

    return response.str();
}

std::string HTTPServer::buildStreamResponse(FrameGenerator frameGenerator) {
    std::ostringstream response;

    response << "HTTP/1.1 200 OK\r\n";
    response << "Content-Type: multipart/x-mixed-replace; boundary=--boundary\r\n";
    response << "Connection: keep-alive\r\n";
    response << "\r\n";

    // Stream frames (simplified MJPEG)
    for (int i = 0; i < 100; i++) {  // Stream 100 frames as demo
        if (!running) break;

        auto frameData = frameGenerator();
        if (frameData.empty()) break;

        response << "----boundary\r\n";
        response << "Content-Type: image/jpeg\r\n";
        response << "Content-Length: " << frameData.size() << "\r\n";
        response << "\r\n";

        // Note: In real implementation, we'd write binary data
        // For now, this is just a structure
        response << "\r\n";
    }

    return response.str();
}
