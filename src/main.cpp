// src/main.cpp
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <iostream>
#include <cstdio>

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
        perror("Failed to create socket.");
        return 1;
    }

    std::cout << "Socket created successfully.\n";

    sockaddr_in serverAddress{}; //IPv4-specific address structure - {} zero-initialises it and then we fill in the details

    serverAddress.sin_family = AF_INET; // IPv4 address structure
    serverAddress.sin_port = htons(5733); 
    /*
    Port numbers are 16-bit ints.
    Network protocols use network byte order - big endian
    Big-endian is a data storage method where the most significant byte of a multi-byte value is stored at the lowest memory address
    htons (host to network short)

    This line sets port 5733 in network byte order
     */ 
    serverAddress.sin_addr.s_addr = INADDR_ANY; //The socket can accept connections addressed to the machine on any suitable local interface

    if (bind(serverSocket, //This is the socket
            reinterpret_cast<sockaddr*>(&serverAddress), //Treats the address of the sockaddr_in object as the expected from the API
            sizeof(serverAddress)) == -1) // This is the server address size
    {
        perror("Failed to bind socket to port 5733.");
        close(serverSocket);
        return 1;
    }

    std::cout << "Socket bound to port 5733.\n";

    if (listen(serverSocket, 5) == -1)
    {
        perror("Failed to listen on socket");
        close(serverSocket);
        return 1;
    }

    std::cout << "Socket is now listening on port 5733.\n";

    std::cout << "Waiting for a client...\n";

    int clientSocket = accept(serverSocket, nullptr, nullptr);

    if (clientSocket == -1){
        perror("Failed to accept");
        close(serverSocket);
        return 1;
    }

    std::cout << "Connected to a client..\n";
    
    close(clientSocket);
    close(serverSocket); // This returns the resource back to the OS
    return 0;
}