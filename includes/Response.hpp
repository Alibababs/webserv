#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include "main.hpp"
#include "Request.hpp"
#include "CGIProcess.hpp"

class Response
{
private:
    std::string _response;
    const Server *_server;

    std::string _getStatusMessage(int statusCode);
    std::string _getContentType(const std::string &path);

    void _sendResponse(int statusCode, const std::string &body, const std::string &contentType);
    void _sendErrorResponse(int statusCode);

    void _handleGetRequest(const Request &request);
    void _handlePostRequest(const Request &request);
    void _handleDeleteRequest(const Request &request);
    void _handleDirectoryListing(const Request &request);

public:
    Response(const Request &request);
    ~Response();

    // Getters
    const std::string &getResponse() const;
    
    // Static method for CGI response formatting
    static std::string formatCGIResponse(const std::string &cgiOutput, bool success);
};

#endif
