#ifndef _FINAL_SOCKET_H_
#define _FINAL_SOCKET_H_

#include <cstddef>
#include <cstdint>
#include <string>


enum class MessageType : std::uint32_t
{
    Register = 1,
    Heartbeat,
    Plugin,
    PluginResult,
    Analyze,
    Progress,
    Report,
    Migrate,
    Checkpoint,
    Quit
};


int connectServer(int port);

int listenServer(int port);

int acceptClient(int listener);

bool sendAll(int fd, const char *data, size_t size);

bool recvAll(int fd, char *data, size_t size);

bool sendMessage(int fd, MessageType type, const std::string &payload);

bool recvMessage(int fd, MessageType &type, std::string &payload);


#endif
