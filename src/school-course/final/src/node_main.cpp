#include "core/node.h"
#include "utils/socket.h"

#include <cstdlib>
#include <iostream>
#include <sstream>


int main(int argc, char **argv)
{
    std::cout << std::unitbuf;

    int port = 25300;
    if (argc > 2)
    {
        std::istringstream in(argv[2]);
        if (!(in >> port) || !(in >> std::ws).eof()) port = -1;
    }

    if (argc < 2 || argc > 3 || (std::string("A") != argv[1] && std::string("B") != argv[1]) || port <= 0 || port > 65535)
    {
        std::cerr << "usage: " << argv[0] << " A|B [port]\n";
        return EXIT_FAILURE;
    }

    int fd = connectServer(port);
    if (-1 == fd) return EXIT_FAILURE;

    Node node(fd, argv[1]);
    return node.run() ? EXIT_SUCCESS : EXIT_FAILURE;
}
