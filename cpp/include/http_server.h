#pragma once

#include <memory>
#include <string>
#include <functional>
#include <map>
#include <thread>

/**
 * HTTP Server for streaming video and accepting servo commands
 * Uses simple HTTP/1.1 implementation suitable for embedded systems
 */
class HTTPServer {
public:
    /**
     * HTTP request handler function type
     * @param path Request path
     * @param method HTTP method (GET, POST)
     * @param body Request body
     * @return Response body
     */
    using RequestHandler = std::function<std::string(
        const std::string& path, const std::string& method, const std::string& body)>;

    /**
     * Constructor
     * @param port Port to listen on
     * @param host Host address (default: 0.0.0.0)
     */
    HTTPServer(int port, const std::string& host = "0.0.0.0");

    ~HTTPServer();

    /**
     * Start HTTP server
     * @return true if successful
     */
    bool start();

    /**
     * Stop HTTP server
     */
    void stop();

    /**
     * Register request handler for a path
     * @param path URL path (e.g., "/api/servo")
     * @param handler Handler function
     */
    void registerHandler(const std::string& path, RequestHandler handler);

    /**
     * Stream frame over HTTP
     * Used for /stream endpoint to send MJPEG stream
     * @param handler Generator function that returns next frame as JPEG bytes
     */
    using FrameGenerator = std::function<std::vector<uint8_t>()>;
    void setFrameGenerator(FrameGenerator generator);

    /**
     * Check if server is running
     * @return true if server is active
     */
    bool isRunning() const;

private:
    int port;
    std::string host;
    bool running;
    int serverSocket;
    std::thread serverThread;
    std::map<std::string, RequestHandler> handlers;
    FrameGenerator frameGenerator;

    /**
     * Main server loop
     */
    void serverLoop();

    /**
     * Handle client connection
     * @param clientSocket Socket of connected client
     */
    void handleClient(int clientSocket);

    /**
     * Parse HTTP request
     * @param request Raw HTTP request
     * @return Tuple of (method, path, headers, body)
     */
    void parseRequest(const std::string& request,
                     std::string& method, std::string& path,
                     std::map<std::string, std::string>& headers,
                     std::string& body);

    /**
     * Build HTTP response
     * @param statusCode HTTP status code
     * @param contentType Content type header
     * @param body Response body
     * @return Complete HTTP response
     */
    std::string buildResponse(int statusCode, const std::string& contentType,
                             const std::string& body);

    /**
     * Build MJPEG streaming response
     * @param frameGenerator Function to get next frame
     * @return MJPEG stream response
     */
    std::string buildStreamResponse(FrameGenerator frameGenerator);
};
