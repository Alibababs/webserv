#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include "main.hpp"
#include "Request.hpp"

class Response
{
private:
    std::string _response;
    const Server *_server;

    std::string _getStatusMessage(int statusCode);
    std::string _getContentType(const std::string &path);

public:
    Response(const Request &request);
    ~Response();

    // Getters
    const std::string &getResponse() const;

    void handleGetRequest(const Request &request);
    void handlePostRequest(const Request &request);
    void handleDeleteRequest(const Request &request);

    void sendErrorResponse(int statusCode);
};

#endif
