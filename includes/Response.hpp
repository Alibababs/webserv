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

public:
    Response(const Request &request);
    ~Response();

    // Getters
    const std::string &getResponse() const;
    const std::string &getBody() const;

    void handleGetRequest(const Request &request);
    void handlePostRequest(const Request &request);
    void handleDeleteRequest(const Request &request);

    void sendErrorResponse(int statusCode);
};

#endif
