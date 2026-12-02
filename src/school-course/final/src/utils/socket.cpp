#include "socket.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>


int connectServer(int port)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (-1 == fd) return -1;

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (-1 == connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)))
    {
        std::perror("connect");
        close(fd);
        return -1;
    }

    return fd;
}


int listenServer(int port)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (-1 == fd) return -1;

    int reuse = 1;
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (-1 == setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) ||
        -1 == bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) || -1 == listen(fd, 2))
    {
        std::perror("listen");
        close(fd);
        return -1;
    }

    return fd;
}


int acceptClient(int listener)
{
    int fd;

    do
    {
        fd = accept(listener, nullptr, nullptr);
    } while (-1 == fd && EINTR == errno);

    return fd;
}


bool sendAll(int fd, const char *data, size_t size)
{
    while (size > 0)
    {
        ssize_t count = send(fd, data, size, MSG_NOSIGNAL);
        if (-1 == count && EINTR == errno) continue;
        if (count <= 0) return false;

        data += count;
        size -= count;
    }

    return true;
}


bool recvAll(int fd, char *data, size_t size)
{
    while (size > 0)
    {
        ssize_t count = recv(fd, data, size, 0);
        if (-1 == count && EINTR == errno) continue;
        if (count <= 0) return false;

        data += count;
        size -= count;
    }

    return true;
}


bool sendMessage(int fd, MessageType type, const std::string &payload)
{
    if (payload.size() > 16 * 1024 * 1024) return false;

    std::uint32_t code = htonl(static_cast<std::uint32_t>(type));
    std::uint32_t size = htonl(static_cast<std::uint32_t>(payload.size()));

    return sendAll(fd, reinterpret_cast<const char *>(&code), sizeof(code)) &&
           sendAll(fd, reinterpret_cast<const char *>(&size), sizeof(size)) && sendAll(fd, payload.data(), payload.size());
}


bool recvMessage(int fd, MessageType &type, std::string &payload)
{
    std::uint32_t code, size;
    if (!recvAll(fd, reinterpret_cast<char *>(&code), sizeof(code)) ||
        !recvAll(fd, reinterpret_cast<char *>(&size), sizeof(size))) return false;

    code = ntohl(code);
    size = ntohl(size);

    if (code < static_cast<std::uint32_t>(MessageType::Register) || code > static_cast<std::uint32_t>(MessageType::Quit) ||
        size > 16 * 1024 * 1024) return false;

    type = static_cast<MessageType>(code);
    payload.resize(size);

    return recvAll(fd, payload.data(), size);
}
