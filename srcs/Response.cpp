#include "Response.hpp"

Response::Response(const Request &request)
{
    _response = "";

    std::string method = request.getMethod();

    if (method == "GET")
        handleGetRequest(request);
    else if (method == "POST")
        handlePostRequest(request);
    else if (method == "DELETE")
        handleDeleteRequest(request);
    else
        sendErrorResponse(405);
}

Response::~Response() {}

const std::string &Response::getResponse() const { return _response; }

void Response::handleGetRequest(const Request &request)
{
    std::string path;
    if (request.getPath() == "/")
        path = "./file/index.html";

    std::ifstream file(path.c_str());
    if (!file.is_open())
    {
        sendErrorResponse(404);
        return;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string body = buffer.str();
    file.close();

    std::stringstream responseStream;
    responseStream << "HTTP/1.1 200 OK\r\n";
    responseStream << "Content-Type: text/html\r\n";
    responseStream << "Content-Length: " << body.size() << "\r\n";
    responseStream << "Connection: close\r\n";
    responseStream << "\r\n";
    responseStream << body;

    _response = responseStream.str();
}

void Response::handlePostRequest(const Request &request)
{
    (void)request;
    // TODO
}

void Response::handleDeleteRequest(const Request &request)
{
    (void)request;
    // TODO
}

std::string Response::_getStatusMessage(int statusCode)
{
    switch (statusCode)
    {
    case 404:
        return "Not Found";
    case 405:
        return "Method Not Allowed";
    default:
        return "Unknown Status";
    }
}

void Response::sendErrorResponse(int statusCode)
{
    std::string statusMessage = _getStatusMessage(statusCode);
    std::stringstream responseStream;

    responseStream << "HTTP/1.1 " << statusCode << " " << statusMessage << "\r\n";
    responseStream << "Content-Type: text/html\r\n";
    responseStream << "Connection: close\r\n";
    responseStream << "\r\n";
    responseStream << "<html><body><h1>" << statusCode << " " << statusMessage << "</h1></body></html>";

    _response = responseStream.str();
}