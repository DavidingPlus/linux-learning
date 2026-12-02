#include "core/center.h"
#include "utils/log.h"
#include "utils/socket.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <sstream>


int main(int argc, char **argv)
{
    std::cout << std::unitbuf;

    int port = 25300;
    if (argc > 1)
    {
        std::istringstream in(argv[1]);
        if (!(in >> port) || !(in >> std::ws).eof()) port = -1;
    }

    if (argc > 2 || port < 0 || port > 65535)
    {
        std::cerr << "usage: " << argv[0] << " [port]\n";
        return EXIT_FAILURE;
    }

    std::filesystem::create_directories("runtime/checkpoints");
    pid_t pid = fork();
    if (pid < 0) return EXIT_FAILURE;

    if (0 == pid)
    {
        bool success = prepareLogs("data", "runtime/logs");
        std::cout << "PREPARE child=" << getpid() << " parent=" << getppid() << " success=" << success << '\n';
        return success ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    int status;
    while (-1 == waitpid(pid, &status, 0))
        if (EINTR != errno) return EXIT_FAILURE;

    if (!WIFEXITED(status) || 0 != WEXITSTATUS(status)) return EXIT_FAILURE;

    std::cout << "PREPARED parent=" << getpid() << " child=" << pid << " exit=" << WEXITSTATUS(status) << '\n';

    int listener = listenServer(port);
    if (-1 == listener) return EXIT_FAILURE;

    sockaddr_in address = {};
    socklen_t size = sizeof(address);
    if (-1 == getsockname(listener, reinterpret_cast<sockaddr *>(&address), &size))
    {
        close(listener);
        return EXIT_FAILURE;
    }

    std::cout << "LISTENING port=" << ntohs(address.sin_port) << '\n';

    Center center;
    return center.run(listener) ? EXIT_SUCCESS : EXIT_FAILURE;
}
