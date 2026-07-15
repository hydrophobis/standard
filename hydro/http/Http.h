#pragma once

#include <string>
#include <vector>
#include <map>
#include <functional>
#include <algorithm>
#include <sstream>
#include <cctype>
#include <iostream>
#include "../net/Socket.h"

namespace http
{

struct Request
{
    std::string Method;
    std::string Path;
    std::vector<std::pair<std::string, std::string>> Headers;
    std::string Body;

    std::string GetHeader(const std::string& name) const
    {
        std::string lowerName = name;
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
        for (const auto& h : Headers)
        {
            std::string key = h.first;
            std::transform(key.begin(), key.end(), key.begin(), ::tolower);
            if (key == lowerName)
            {
                return h.second;
            }
        }
        return "";
    }
};

struct Response
{
    int Status = 200;
    std::string StatusMessage = "OK";
    std::vector<std::pair<std::string, std::string>> Headers;
    std::string Body;

    std::string GetHeader(const std::string& name) const
    {
        std::string lowerName = name;
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
        for (const auto& h : Headers)
        {
            std::string key = h.first;
            std::transform(key.begin(), key.end(), key.begin(), ::tolower);
            if (key == lowerName)
            {
                return h.second;
            }
        }
        return "";
    }
};

namespace detail
{

inline std::string ReadUntil(net::Socket& socket, std::string& buffer, const std::string& delimiter)
{
    char temp[4096];
    while (true)
    {
        size_t pos = buffer.find(delimiter);
        if (pos != std::string::npos)
        {
            std::string part = buffer.substr(0, pos + delimiter.size());
            buffer = buffer.substr(pos + delimiter.size());
            return part;
        }
        int bytes = socket.Receive(temp, sizeof(temp));
        if (bytes <= 0)
        {
            std::string part = buffer;
            buffer.clear();
            return part;
        }
        buffer.append(temp, bytes);
    }
}

inline Request ReceiveRequest(net::Socket& socket)
{
    std::string buffer;
    std::string headersPart = ReadUntil(socket, buffer, "\r\n\r\n");

    Request req;
    size_t pos = 0;
    size_t lineEnd = headersPart.find("\r\n");
    if (lineEnd == std::string::npos)
    {
        return req;
    }

    std::string requestLine = headersPart.substr(0, lineEnd);
    pos = lineEnd + 2;

    size_t space1 = requestLine.find(' ');
    size_t space2 = requestLine.find(' ', space1 + 1);
    if (space1 != std::string::npos && space2 != std::string::npos)
    {
        req.Method = requestLine.substr(0, space1);
        req.Path = requestLine.substr(space1 + 1, space2 - space1 - 1);
    }

    size_t contentLength = 0;

    while (true)
    {
        lineEnd = headersPart.find("\r\n", pos);
        if (lineEnd == std::string::npos)
        {
            break;
        }
        std::string line = headersPart.substr(pos, lineEnd - pos);
        pos = lineEnd + 2;
        if (line.empty())
        {
            break;
        }

        size_t colon = line.find(':');
        if (colon != std::string::npos)
        {
            std::string key = line.substr(0, colon);
            std::string value = line.substr(colon + 1);
            
            auto trim = [](std::string& s)
            {
                s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
                    return !std::isspace(ch);
                }));
                s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
                    return !std::isspace(ch);
                }).base(), s.end());
            };
            trim(key);
            trim(value);
            req.Headers.push_back({key, value});

            std::string lowerKey = key;
            std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), ::tolower);
            if (lowerKey == "content-length")
            {
                contentLength = std::stoull(value);
            }
        }
    }

    if (contentLength > 0)
    {
        while (buffer.size() < contentLength)
        {
            char temp[4096];
            int bytes = socket.Receive(temp, sizeof(temp));
            if (bytes <= 0)
            {
                break;
            }
            buffer.append(temp, bytes);
        }
        req.Body = buffer.substr(0, contentLength);
    }

    return req;
}

inline Response ReceiveResponse(net::Socket& socket)
{
    std::string buffer;
    std::string headersPart = ReadUntil(socket, buffer, "\r\n\r\n");

    Response res;
    size_t pos = 0;
    size_t lineEnd = headersPart.find("\r\n");
    if (lineEnd == std::string::npos)
    {
        return res;
    }

    std::string statusLine = headersPart.substr(0, lineEnd);
    pos = lineEnd + 2;

    size_t space1 = statusLine.find(' ');
    size_t space2 = statusLine.find(' ', space1 + 1);
    if (space1 != std::string::npos)
    {
        if (space2 != std::string::npos)
        {
            res.Status = std::stoi(statusLine.substr(space1 + 1, space2 - space1 - 1));
            res.StatusMessage = statusLine.substr(space2 + 1);
        }
        else
        {
            res.Status = std::stoi(statusLine.substr(space1 + 1));
        }
    }

    size_t contentLength = 0;

    while (true)
    {
        lineEnd = headersPart.find("\r\n", pos);
        if (lineEnd == std::string::npos)
        {
            break;
        }
        std::string line = headersPart.substr(pos, lineEnd - pos);
        pos = lineEnd + 2;
        if (line.empty())
        {
            break;
        }

        size_t colon = line.find(':');
        if (colon != std::string::npos)
        {
            std::string key = line.substr(0, colon);
            std::string value = line.substr(colon + 1);
            
            auto trim = [](std::string& s)
            {
                s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
                    return !std::isspace(ch);
                }));
                s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
                    return !std::isspace(ch);
                }).base(), s.end());
            };
            trim(key);
            trim(value);
            res.Headers.push_back({key, value});

            std::string lowerKey = key;
            std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), ::tolower);
            if (lowerKey == "content-length")
            {
                contentLength = std::stoull(value);
            }
        }
    }

    if (contentLength > 0)
    {
        while (buffer.size() < contentLength)
        {
            char temp[4096];
            int bytes = socket.Receive(temp, sizeof(temp));
            if (bytes <= 0)
            {
                break;
            }
            buffer.append(temp, bytes);
        }
        res.Body = buffer.substr(0, contentLength);
    }
    else
    {
        char temp[4096];
        while (true)
        {
            int bytes = 0;
            try
            {
                bytes = socket.Receive(temp, sizeof(temp));
            }
            catch (...)
            {
                break;
            }
            if (bytes <= 0)
            {
                break;
            }
            buffer.append(temp, bytes);
        }
        res.Body = buffer;
    }

    return res;
}

inline std::string BuildRequestString(const Request& req, const std::string& host)
{
    std::stringstream ss;
    ss << req.Method << " " << req.Path << " HTTP/1.1\r\n";
    ss << "Host: " << host << "\r\n";
    
    for (const auto& h : req.Headers)
    {
        std::string key = h.first;
        std::transform(key.begin(), key.end(), key.begin(), ::tolower);
        if (key == "content-length" || key == "host")
        {
            continue;
        }
        ss << h.first << ": " << h.second << "\r\n";
    }
    if (!req.Body.empty())
    {
        ss << "Content-Length: " << req.Body.size() << "\r\n";
    }
    ss << "\r\n";
    ss << req.Body;
    return ss.str();
}

} // namespace detail

class HttpClient
{
public:
    HttpClient() = default;

    Response Send(const Request& request, const std::string& host, uint16_t port)
    {
        net::TcpClient client;
        client.Connect(host, port);
        std::string reqStr = detail::BuildRequestString(request, host);
        client.Send(reqStr.data(), static_cast<int>(reqStr.size()));
        return detail::ReceiveResponse(client.GetSocket());
    }
};

class HttpServer
{
public:
    using HttpHandler = std::function<Response(const Request&)>;

    HttpServer()
        : server_(0)
    {
    }

    explicit HttpServer(uint16_t port, size_t threadPoolSize = std::thread::hardware_concurrency())
        : server_(port, threadPoolSize)
    {
    }

    void Get(const std::string& path, HttpHandler handler)
    {
        handlers_[{"GET", path}] = std::move(handler);
    }

    void Post(const std::string& path, HttpHandler handler)
    {
        handlers_[{"POST", path}] = std::move(handler);
    }

    void RegisterHandler(const std::string& method, const std::string& path, HttpHandler handler)
    {
        handlers_[{method, path}] = std::move(handler);
    }

    void Start()
    {
        server_.StartAccepting([this](std::unique_ptr<net::Socket> socket)
        {
            try
            {
                Request req = detail::ReceiveRequest(*socket);
                Response res;

                auto it = handlers_.find({req.Method, req.Path});
                if (it != handlers_.end())
                {
                    res = it->second(req);
                }
                else
                {
                    res.Status = 404;
                    res.StatusMessage = "Not Found";
                    res.Body = "404 Not Found";
                }

                bool hasContentLength = false;
                for (const auto& h : res.Headers)
                {
                    std::string key = h.first;
                    std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                    if (key == "content-length")
                    {
                        hasContentLength = true;
                        break;
                    }
                }

                std::stringstream ss;
                ss << "HTTP/1.1 " << res.Status << " " << res.StatusMessage << "\r\n";
                for (const auto& h : res.Headers)
                {
                    ss << h.first << ": " << h.second << "\r\n";
                }
                if (!hasContentLength)
                {
                    ss << "Content-Length: " << res.Body.size() << "\r\n";
                }
                ss << "\r\n";
                ss << res.Body;

                std::string resStr = ss.str();
                socket->Send(resStr.data(), static_cast<int>(resStr.size()));
            }
            catch (const std::exception& e)
            {
                std::cerr << "HTTP handler error: " << e.what() << std::endl;
            }
            socket->Close();
        });
    }

    void Stop()
    {
        server_.StopAccepting();
    }

private:
    struct HandlerKey
    {
        std::string Method;
        std::string Path;

        bool operator<(const HandlerKey& other) const
        {
            if (Method != other.Method)
            {
                return Method < other.Method;
            }
            return Path < other.Path;
        }
    };

    net::TcpServer server_;
    std::map<HandlerKey, HttpHandler> handlers_;
};

} // namespace http
