#include <sys/socket.h> // For socket functions
#include <netinet/in.h> // For sockaddr_in structure
#include <unistd.h> // For close function
#include <iostream> // For standard input/output streams
#include <cstdio> // For perror function
#include <vector> // For std::vector
#include <cstdint> // For fixed-width integer types
#include <map> // For std::map
#include <fstream> // For file stream operations

/*
    constructPDF: Constructs a PDF file from a map of fragments.
    To do so, it iterates through the map, writing each fragment's payload to a file named "reconstructed.pdf".
    If the file cannot be created or written to, it prints an error message and returns 1. If the PDF file is successfully created, it prints a success message and returns 0.
*/

int constructPDF(const std::map<uint16_t, std::vector<uint8_t>>& fragments){ // Takes a map of fragments, where each fragment is represented by a sequence number and its corresponding payload (a vector of bytes).
    if (!fragments.empty())
    {
        std::ofstream pdfFile("reconstructed.pdf", std::ios::binary); // Opens the file in binary mode to ensure that the data is written correctly, especially for non-text files like PDFs.

        if (!pdfFile) // Checks if the file was successfully opened. If not, it prints an error message and returns 1.
        {
            perror("Failed to create PDF file.");
            return 1;
        }
        for (const auto& [sequenceNumber, payload] : fragments) // Iterates through the map of fragments, where each fragment is represented by a sequence number and its corresponding payload (a vector of bytes).
        {
            pdfFile.write(reinterpret_cast<const char*>(payload.data()),static_cast<std::streamsize>(payload.size()));

            /*
            Writes the payload of the current fragment to the PDF file.
            The payload is cast to a const char* because std::ofstream::write expects a pointer to a character array.
            The size of the payload is cast to std::streamsize to match the expected type for the write function.
            */

            std::cout << "Written fragment " << sequenceNumber << " to PDF file.\n";
        }
        pdfFile.close(); 
        
        if (!pdfFile) // Checks if the file was successfully closed. If not, it prints an error message and returns 1.
        {
            perror("Failed to finish writing PDF file.");
            return 1;
        }

        std::cout << "Reconstructed PDF file created successfully.\n";
    }
    return 0;
}

/*
    forwardData: Forwards data to a specified port (5744) on the local machine.
    It creates a socket, connects to the specified port, and sends the provided data.
    If any step fails (socket creation, connection, or sending), it prints an error message and returns false.
    If the data is successfully forwarded, it prints the number of bytes sent and returns true.
*/

bool forwardData(const uint8_t* data, size_t length) // Takes a pointer to the data to be forwarded and its length as parameters.
{
    if (length == 0) // If there's no data to forward, it returns true, indicating that the operation was successful (since there's nothing to do).
    {
        return true;
    }

    int forwardSocket = socket(AF_INET, SOCK_STREAM, 0); // Creates a TCP socket for forwarding data.

    if (forwardSocket == -1) // If the socket cannot be created, it prints an error message and returns false.
    {
        perror("Failed to create forwarding socket");
        return false;
    }

    sockaddr_in forwardAddress{}; // Initializes a sockaddr_in structure to specify the address and port to which the data will be forwarded.
    forwardAddress.sin_family = AF_INET; // Specifies that the address is an IPv4 address.
    forwardAddress.sin_port = htons(5744); // Specifies the port number (5744) in network byte order (big-endian).
    forwardAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // Specifies that the data should be forwarded to the loopback address

    if (connect( forwardSocket, reinterpret_cast<sockaddr*>(&forwardAddress), sizeof(forwardAddress)) == -1) 
    // Attempts to connect the socket to the specified address and port. If the connection fails, it prints an error message, closes the socket, and returns false.
    {
        perror("Failed to connect to port 5744");
        close(forwardSocket);
        return false;
    }

    size_t bytesSent = 0; // Initializes a counter to keep track of the number of bytes sent.

    while (bytesSent < length)
    {
        /*
        Sends data through the forwarding socket.
        The send function is called in a loop to ensure that all data is sent, as send may not send all bytes in one call.
        The MSG_NOSIGNAL flag is used to prevent the sending of a SIGPIPE signal if the connection is broken, which would end the program.
        */

        ssize_t result = send(forwardSocket, data + bytesSent, length - bytesSent, MSG_NOSIGNAL);

        if (result < 0) // If sending fails, it prints an error message, closes the socket, and returns false.
        {
            perror("Failed to forward data");
            close(forwardSocket);
            return false;
        }

        if (result == 0) // If the connection is closed by the peer, it prints an error message, closes the socket, and returns false.
        {
            perror("Forwarding connection stopped sending data."); // The is an error since the client closed the connection, which is unexpected in this scenario.
            close(forwardSocket);
            return false;
        }

        bytesSent += static_cast<size_t>(result); // Updates the counter with the number of bytes successfully sent in this iteration.
    }

    std::cout << "Forwarded " << bytesSent << " bytes to port 5744.\n"; // Prints the total number of bytes successfully forwarded to the specified port.

    close(forwardSocket);
    return true;
}

/*
    main: The entry point of the program.
    It creates a server socket, binds it to port 5733, and listens for incoming connections.
    When a client connects, it receives data, processes CTFS transmissions, forwards non-CTFS data, and reconstructs a PDF from received fragments.
    Finally, it closes the sockets and exits.
*/

int main()
{
    size_t offset = 0; // Initializes an offset variable to keep track of the current position in the received data buffer.
    constexpr size_t CTFS_HEADER_SIZE = 16; // Defines a constant for the size of the CTFS header, which is used to identify and process CTFS transmissions.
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

    /*
    The if statement above tells the OS to start listening for incoming connections on the socket. 
    The second parameter (5) is the backlog, which defines the maximum length of the queue of pending connections. 
    If the listen call fails, it prints an error message, closes the socket, and returns 1.
    */

    std::cout << "Socket is now listening on port 5733.\n";

    std::cout << "Waiting for a client...\n";

    int clientSocket = accept(serverSocket, nullptr, nullptr); // Accepts an incoming connection. The second and third parameters are set to nullptr, indicating that the server does not need to know the client's address information.

    if (clientSocket == -1){ // If the accept call fails, it prints an error message, closes the server socket, and returns 1.
        perror("Failed to accept");
        close(serverSocket);
        return 1;
    }

    std::cout << "Connected to a client!\n";

    uint8_t buffer[1024]; // Creates a buffer to hold incoming data. The size of the buffer is 1024 bytes, which means it can hold up to 1024 bytes of data at a time.
    std::vector<uint8_t> receivedData; // Creates a vector to store all the received data. The vector will dynamically resize as more data is received, allowing it to hold an arbitrary amount of data.
    std::map<uint16_t, std::vector<uint8_t>> fragments; // Creates a map to store fragments of data. Each fragment is associated with a sequence number (uint16_t) and its corresponding payload (a vector of bytes). This allows the program to reconstruct the original data from the received fragments.
    while(true){ //while(true) is used because it has to be explicitly broken with return or break
        ssize_t bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytesReceived == -1){ // If the recv call fails, it prints an error message, closes both the client and server sockets, and returns 1.
            perror("An error occurred when receiving data");
            close(clientSocket);
            close(serverSocket);
            return 1;
        }else if (bytesReceived == 0){ // If the client has closed the connection (indicated by recv returning 0), it prints a message indicating that the client has finished sending data and breaks out of the loop to stop receiving data.
            std::cout << "Client finished sending data\n";
            break;
        }
        else{ 
            // If data is successfully received, it prints the number of bytes received and appends the received data to the receivedData vector.
            // The received data is copied from the buffer to the end of the receivedData vector using the insert method, which takes the range of data to be inserted (from buffer to buffer + bytesReceived).
            std::cout << bytesReceived << " bytes recieved!\n";
            receivedData.insert(receivedData.end(), buffer, buffer + bytesReceived);
        }      
    }

    std::cout << "Total bytes received: " << receivedData.size() << "\n";

    while (offset < receivedData.size()) 
    {
        /*
        This loop processes the received data, checking for CTFS transmissions and handling non-CTFS traffic.
        It continues until all received data has been processed (i.e., until the offset reaches the end of the receivedData vector).
        */

        size_t remaining = receivedData.size() - offset; // Calculates the number of bytes remaining to be processed in the receivedData vector, based on the current offset.

        bool isCTFS =
            remaining >= 4 &&
            receivedData[offset] == 'C' &&
            receivedData[offset + 1] == 'T' &&
            receivedData[offset + 2] == 'F' &&
            receivedData[offset + 3] == 'S';
            /*
            Checks if the current position in the receivedData vector (starting at the offset) contains a CTFS transmission.
            It does this by checking if there are at least 4 bytes remaining and if those bytes match the ASCII characters 'C', 'T', 'F', and 'S'. 
            If both conditions are met, isCTFS is set to true; otherwise, it is set to false.
            */

        if (isCTFS) // If a CTFS transmission is detected, it processes the CTFS header and payload.
        {
            if (remaining < CTFS_HEADER_SIZE) // If there are not enough bytes remaining to read the complete CTFS header, it prints an error message and breaks out of the loop to stop processing data.
            {
                perror("Incomplete CTFS header.");
                break;
            }

            uint16_t payloadLength =(static_cast<uint16_t>(receivedData[offset + 6]) << 8) | receivedData[offset + 7];     
            /* 
            Extracts the payload length from the CTFS header. 
            The payload length is stored in bytes 6 and 7 of the header, with byte 6 being the high byte and byte 7 being the low byte. 
            The two bytes are combined to form a 16-bit unsigned integer representing the length of the payload.  
            The static_cast<uint16_t> is used to ensure that the bytes are treated as unsigned 16-bit integers before performing the operations.
            */
            size_t recordEnd = offset + CTFS_HEADER_SIZE + payloadLength;
            // Calculates the end position of the current CTFS record (header + payload) based on the current offset, the size of the CTFS header, and the extracted payload length.

            uint16_t sequenceNumber = (static_cast<uint16_t>(receivedData[offset + 4]) << 8) | receivedData[offset + 5];
            // Extracts the sequence number from the CTFS header. The sequence number is stored in bytes 4 and 5 of the header, with byte 4 being the high byte and byte 5 being the low byte.

            if (receivedData.size() >= recordEnd) // If there are enough bytes remaining to read the complete CTFS record (header + payload), it processes the record and stores the payload in the fragments map.
            {
                std::cout << "Complete CTFS transmission received!\n";
                std::vector<uint8_t> payload(receivedData.begin() + offset + CTFS_HEADER_SIZE, receivedData.begin() + recordEnd); 
                // Extracts the payload from the receivedData vector based on the calculated recordEnd position and the size of the CTFS header. The payload is stored in a vector of bytes.
                fragments[sequenceNumber] = std::move(payload);
                // Stores the extracted payload in the fragments map, using the sequence number as the key. The std::move function is used to efficiently transfer ownership of the payload vector to the map, avoiding unnecessary copying.
                std::cout << "Stored fragment "<< sequenceNumber << " containing " << fragments[sequenceNumber].size() << " bytes.\n";

                offset = recordEnd; // Updates the offset to point to the next position in the receivedData vector after the current CTFS record, so that the next iteration of the loop can process any remaining data.
            }
            else // If there are not enough bytes remaining to read the complete CTFS record, it prints an error message and breaks out of the loop to stop processing data.
            {
                perror("Incomplete CTFS transmission.");
                break;
            }

        }
        else // If a CTFS transmission is not detected, it processes the non-CTFS traffic and forwards it to the specified port (5744).
        {
            std::cout << "Non-CTFS traffic detected!\n";

            size_t forwardStart = offset; // Marks the starting position of the non-CTFS data to be forwarded. This is used later to determine how many bytes of non-CTFS data need to be sent to the forwarding port.


            while (offset + 4 <= receivedData.size()) 
            {
                /* 
                This loop searches for the next occurrence of a CTFS transmission in the receivedData vector, starting from the current offset. 
                It continues until either a CTFS transmission is found or there are fewer than 4 bytes remaining to check for a CTFS header.
                */

                bool foundCTFS =
                    receivedData[offset] == 'C' &&
                    receivedData[offset + 1] == 'T' &&
                    receivedData[offset + 2] == 'F' &&
                    receivedData[offset + 3] == 'S'; 
                    // Checks if the current position in the receivedData vector (starting at the offset) contains a CTFS transmission by comparing the next 4 bytes to the ASCII characters 'C', 'T', 'F', and 'S'.

                if (foundCTFS) // If a CTFS transmission is found, it breaks out of the loop to stop searching for non-CTFS data.
                {
                    break;
                }

                offset++; // If a CTFS transmission is not found, it increments the offset to check the next byte in the receivedData vector for a potential CTFS header.
            }

            if (offset + 4 > receivedData.size()) 
            {
                /* 
                If there are fewer than 4 bytes remaining in the receivedData vector after the current offset, it means that there is no complete CTFS header to check for. 
                In this case, it sets the offset to the end of the receivedData vector to ensure that all remaining non-CTFS data is forwarded.
                */
                
                offset = receivedData.size();
            }

            size_t bytesToForward = offset - forwardStart; 
            // Calculates the number of bytes of non-CTFS data that need to be forwarded by subtracting the forwardStart position from the current offset. 
            // This gives the length of the non-CTFS data segment.

            if (!forwardData( receivedData.data() + forwardStart, bytesToForward)) 
            {
               // Calls the forwardData function to send the non-CTFS data to the specified port (5744). 
               // If the forwarding fails, it prints an error message and breaks out of the loop to stop processing data.

                perror("Failed to forward non-CTFS data.");
                
                close(clientSocket);
                close(serverSocket);
                return 1;
            }

            continue; // Continues to the next iteration of the outer while loop to process any remaining data in the receivedData vector, starting from the updated offset.
        }
    }

    if (constructPDF(fragments) != 0) 
    {
        // After processing all received data, it calls the constructPDF function to reconstruct a PDF file from the collected fragments. 
        // If the PDF reconstruction fails (i.e., the function returns a non-zero value), it prints an error message.
        perror("PDF reconstruction failed.");
        close(clientSocket);
        close(serverSocket);
        return 1;
    }

// Close sockets
    close(clientSocket);
    close(serverSocket); // This returns the resource back to the OS
    return 0;
}