// src/main.cpp
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <iostream>

int main()
{
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    /*
    AF_INET --- IPv4
    SOCK_STREAM --- Stream-based socket (TCP)
    0 --- Use the normal/default protocol for those choices

    This line is essentially telling linux to give us an IPv4 address
    */

    if (serverSocket == -1) // If the socket cannot be created
    {
        std::cerr << "Failed to create socket.\n";
        return 1;
    }

    std::cout << "Socket created successfully.\n";

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(5733);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket,
            reinterpret_cast<sockaddr*>(&serverAddress),
            sizeof(serverAddress)) == -1)
    {
        std::cerr << "Failed to bind socket to port 5733.\n";
        close(serverSocket);
        return 1;
    }

    std::cout << "Socket bound to port 5733.\n";


    close(serverSocket); // This returns the resource back to the OS
    return 0;
}