#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <stdexcept>
#include <memory>
#include <functional>
#include <array>
#include <atomic>
#include <thread>
#include <vector>
#include <iostream>
#include "../tpool/ThreadPool.h"

namespace net
{

class WinsockInitializer
{
public:
    WinsockInitializer()
    {
        WSADATA wsaData;
        int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (result != 0)
        {
            throw std::runtime_error("WSAStartup failed with error: " + std::to_string(result));
        }
    }

    ~WinsockInitializer()
    {
        WSACleanup();
    }
};

inline WinsockInitializer& GetWinsockInitializer()
{
    static WinsockInitializer initializer;
    return initializer;
}

class Socket
{
public:
    Socket()
        : socket_(INVALID_SOCKET)
    {
        GetWinsockInitializer(); // Ensure Winsock is initialized
        socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (socket_ == INVALID_SOCKET)
        {
            throw std::runtime_error("socket() failed with error: " + std::to_string(WSAGetLastError()));
        }
    }

    explicit Socket(SOCKET socket)
        : socket_(socket)
    {
    }

    Socket(Socket&& other) noexcept
        : socket_(other.socket_)
    {
        other.socket_ = INVALID_SOCKET;
    }

    Socket& operator=(Socket&& other) noexcept
    {
        if (this != &other)
        {
            Close();
            socket_ = other.socket_;
            other.socket_ = INVALID_SOCKET;
        }
        return *this;
    }

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    ~Socket()
    {
        Close();
    }

    void Close()
    {
        if (socket_ != INVALID_SOCKET)
        {
            closesocket(socket_);
            socket_ = INVALID_SOCKET;
        }
    }

    void Bind(uint16_t port, const std::string& address = "0.0.0.0")
    {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

        if (::bind(socket_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR)
        {
            throw std::runtime_error("bind() failed with error: " + std::to_string(WSAGetLastError()));
        }
    }

    void Listen(int backlog = SOMAXCONN)
    {
        if (::listen(socket_, backlog) == SOCKET_ERROR)
        {
            throw std::runtime_error("listen() failed with error: " + std::to_string(WSAGetLastError()));
        }
    }

    std::unique_ptr<Socket> Accept()
    {
        sockaddr_in clientAddr{};
        int addrLen = sizeof(clientAddr);
        SOCKET clientSocket = ::accept(socket_, reinterpret_cast<sockaddr*>(&clientAddr), &addrLen);
        if (clientSocket == INVALID_SOCKET)
        {
            throw std::runtime_error("accept() failed with error: " + std::to_string(WSAGetLastError()));
        }
        return std::make_unique<Socket>(clientSocket);
    }

    void Connect(const std::string& host, uint16_t port)
    {
        addrinfo hints{};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;

        addrinfo* result = nullptr;
        std::string portStr = std::to_string(port);
        int iResult = getaddrinfo(host.c_str(), portStr.c_str(), &hints, &result);
        if (iResult != 0)
        {
            throw std::runtime_error("getaddrinfo failed with error: " + std::to_string(iResult));
        }

        // Attempt to connect to an address until one succeeds
        for (addrinfo* ptr = result; ptr != nullptr; ptr = ptr->ai_next)
        {
            if (::connect(socket_, ptr->ai_addr, static_cast<int>(ptr->ai_addrlen)) == SOCKET_ERROR)
            {
                closesocket(socket_);
                socket_ = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
                if (socket_ == INVALID_SOCKET)
                {
                    freeaddrinfo(result);
                    throw std::runtime_error("socket() failed with error: " + std::to_string(WSAGetLastError()));
                }
                continue;
            }
            break; // Successfully connected
        }

        freeaddrinfo(result);

        if (socket_ == INVALID_SOCKET)
        {
            throw std::runtime_error("Unable to connect to host");
        }
    }

    int Send(const void* buffer, int length, int flags = 0)
    {
        int result = ::send(socket_, static_cast<const char*>(buffer), length, flags);
        if (result == SOCKET_ERROR)
        {
            throw std::runtime_error("send() failed with error: " + std::to_string(WSAGetLastError()));
        }
        return result;
    }

    int Receive(void* buffer, int length, int flags = 0)
    {
        int result = ::recv(socket_, static_cast<char*>(buffer), length, flags);
        if (result == SOCKET_ERROR)
        {
            throw std::runtime_error("recv() failed with error: " + std::to_string(WSAGetLastError()));
        throw std::runtime_error("recv() failed with error: " + std::to_string(WSAGetLastError()));
        }
        return result;
    }

    void SetNonBlocking(bool nonBlocking = true)
    {
        u_long mode = nonBlocking ? 1 : 0;
        if (ioctlsocket(socket_, FIONBIO, &mode) == SOCKET_ERROR)
        {
            throw std::runtime_error("ioctlsocket() failed with error: " + std::to_string(WSAGetLastError()));
        }
    }

    SOCKET NativeHandle() const
    {
        return socket_;
    }

    bool IsValid() const
    {
        return socket_ != INVALID_SOCKET;
    }

private:
    SOCKET socket_;
};

class TcpClient
{
public:
    TcpClient() = default;

    explicit TcpClient(Socket socket)
        : socket_(std::move(socket))
    {
    }

    void Connect(const std::string& host, uint16_t port)
    {
        socket_ = Socket();
        socket_.Connect(host, port);
    }

    void Send(const void* buffer, int length, int flags = 0)
    {
        socket_.Send(buffer, length, flags);
    }

    int Receive(void* buffer, int length, int flags = 0)
    {
        return socket_.Receive(buffer, length, flags);
    }

    std::string ReceiveString(int length, int flags = 0)
    {
        std::vector<char> buffer(length);
        int bytesReceived = Receive(buffer.data(), length, flags);
        return std::string(buffer.data(), bytesReceived);
    }

    void Close()
    {
        socket_.Close();
    }

    bool IsConnected() const
    {
        return socket_.IsValid();
    }

    const Socket& GetSocket() const
    {
        return socket_;
    }

    Socket& GetSocket()
    {
        return socket_;
    }

private:
    Socket socket_;
};

class TcpServer
{
public:
    using ConnectionHandler = std::function<void(std::unique_ptr<Socket>)>;

    TcpServer()
        : threadPool_(std::thread::hardware_concurrency())
    {
    }

    explicit TcpServer(uint16_t port, size_t threadPoolSize = std::thread::hardware_concurrency())
        : threadPool_(threadPoolSize)
    {
        listenSocket_ = Socket();
        listenSocket_.Bind(port);
        listenSocket_.Listen();
    }

    void StartAccepting(ConnectionHandler handler)
    {
        accepting_ = true;
        acceptThread_ = std::thread([this, handler = std::move(handler)]()
        {
            while (accepting_)
            {
                try
                {
                    auto clientSocket = listenSocket_.Accept();
                    auto sharedSocket = std::make_shared<std::unique_ptr<Socket>>(std::move(clientSocket));
                    threadPool_.Enqueue([handler, sharedSocket]()
                    {
                        handler(std::move(*sharedSocket));
                    });
                }
                catch (const std::exception& e)
                {
                    if (accepting_)
                    {
                        std::cerr << "Accept error: " << e.what() << std::endl;
                    }
                }
            }
        });
    }

    void StopAccepting()
    {
        accepting_ = false;
        listenSocket_.Close();
        if (acceptThread_.joinable())
        {
            acceptThread_.join();
        }
    }

    ~TcpServer()
    {
        StopAccepting();
    }

private:
    Socket listenSocket_;
    std::thread acceptThread_;
    std::atomic<bool> accepting_{false};

    tpool::ThreadPool threadPool_;
};

}