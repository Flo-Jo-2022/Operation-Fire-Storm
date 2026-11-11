// src/main.cpp
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <iostream>
#include <cstdio>
#include <vector>
#include <cstdint>
#include <map>
#include <fstream>

int constructPDF(const std::map<uint16_t, std::vector<uint8_t>>& fragments){
    if (!fragments.empty())
    {
        std::ofstream pdfFile("reconstructed.pdf", std::ios::binary);
        if (!pdfFile)
        {
            perror("Failed to create PDF file.");
            return 1;
        }
        for (const auto& [sequenceNumber, payload] : fragments)
        {
            pdfFile.write(reinterpret_cast<const char*>(payload.data()),static_cast<std::streamsize>(payload.size()));
            std::cout << "Written fragment " << sequenceNumber << " to PDF file.\n";
        }
        pdfFile.close(); 
        
        if (!pdfFile)
        {
            perror("Failed to finish writing PDF file.");
            return 1;
        }

        std::cout << "Reconstructed PDF file created successfully.\n";
    }
    return 0;
}

bool forwardData(const uint8_t* data, size_t length)
{
    if (length == 0)
    {
        return true;
    }

    int forwardSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (forwardSocket == -1)
    {
        perror("Failed to create forwarding socket");
        return false;
    }

    sockaddr_in forwardAddress{};
    forwardAddress.sin_family = AF_INET;
    forwardAddress.sin_port = htons(5744);
    forwardAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(
        forwardSocket,
        reinterpret_cast<sockaddr*>(&forwardAddress),
        sizeof(forwardAddress)
    ) == -1)
    {
        perror("Failed to connect to port 5744");
        close(forwardSocket);
        return false;
    }

    size_t bytesSent = 0;

    while (bytesSent < length)
    {
        ssize_t result = send(
            forwardSocket,
            data + bytesSent,
            length - bytesSent,
            MSG_NOSIGNAL
        );

        if (result < 0)
        {
            perror("Failed to forward data");
            close(forwardSocket);
            return false;
        }

        if (result == 0)
        {
            std::cerr << "Forwarding connection stopped sending data.\n";
            close(forwardSocket);
            return false;
        }

        bytesSent += static_cast<size_t>(result);
    }

    std::cout << "Forwarded " << bytesSent
              << " bytes to port 5744.\n";

    close(forwardSocket);
    return true;
}

int main()
{
    size_t offset = 0;
    constexpr size_t CTFS_HEADER_SIZE = 16;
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

    std::cout << "Connected to a client!\n";

    uint8_t buffer[1024];
    std::vector<uint8_t> receivedData;
    std::map<uint16_t, std::vector<uint8_t>> fragments;
    while(true){ //while(true) is used because it has to be explicitly broken with return or break
        ssize_t bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytesReceived == -1){
            perror("An error occurred when receiving data");
            close(clientSocket);
            close(serverSocket);
            return 1;
        }else if (bytesReceived == 0){
            std::cout << "Client finished sending data\n";
            break;
        }
        else{
            std::cout << bytesReceived << " bytes recieved!\n";
            receivedData.insert(receivedData.end(), buffer, buffer + bytesReceived);
        }      
    }

    std::cout << "Total bytes received: " << receivedData.size() << "\n";

    while (offset < receivedData.size())
    {
        size_t remaining = receivedData.size() - offset;

        bool isCTFS =
            remaining >= 4 &&
            receivedData[offset] == 'C' &&
            receivedData[offset + 1] == 'T' &&
            receivedData[offset + 2] == 'F' &&
            receivedData[offset + 3] == 'S';

        if (isCTFS)
        {
            uint16_t payloadLength =(static_cast<uint16_t>(receivedData[offset + 6]) << 8) | receivedData[offset + 7];       
            size_t recordEnd = offset + CTFS_HEADER_SIZE + payloadLength;

            if (remaining < CTFS_HEADER_SIZE)
            {
                std::cerr << "Incomplete CTFS header.\n";
                break;
            }

            uint16_t sequenceNumber = (static_cast<uint16_t>(receivedData[offset + 4]) << 8) | receivedData[offset + 5];

            if (receivedData.size() >= recordEnd)
            {
                std::cout << "Complete CTFS transmission received!\n";
                std::vector<uint8_t> payload(receivedData.begin() + offset + CTFS_HEADER_SIZE, receivedData.begin() + recordEnd);
                fragments[sequenceNumber] = std::move(payload);
                std::cout << "Stored fragment "<< sequenceNumber << " containing " << fragments[sequenceNumber].size() << " bytes.\n";

                offset = recordEnd;
            }
            else
            {
                perror("Incomplete CTFS transmission.");
                break;
            }

            // After successfully processing the record:
        }
        else
        {
            std::cout << "Non-CTFS traffic detected!\n";

            size_t forwardStart = offset;

            // Search for the next CTFS marker
            while (offset + 4 <= receivedData.size())
            {
                bool foundCTFS =
                    receivedData[offset] == 'C' &&
                    receivedData[offset + 1] == 'T' &&
                    receivedData[offset + 2] == 'F' &&
                    receivedData[offset + 3] == 'S';

                if (foundCTFS)
                {
                    break;
                }

                offset++;
            }

            // If no CTFS marker was found, forward the rest
            if (offset + 4 > receivedData.size())
            {
                offset = receivedData.size();
            }

            size_t bytesToForward = offset - forwardStart;

            if (!forwardData(
                receivedData.data() + forwardStart,
                bytesToForward
            ))
            {
                std::cerr << "Failed to forward non-CTFS data.\n";
                break;
            }

            continue;
        }
    }

    // Receive and process all incoming data

    if (constructPDF(fragments) != 0)
    {
        perror("PDF reconstruction failed.");
    }

// Close sockets
    close(clientSocket);
    close(serverSocket); // This returns the resource back to the OS
    return 0;
}