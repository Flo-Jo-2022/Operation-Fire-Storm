# Operation-Fire-Storm
*C++ implementation for the CoreTech Security Operation FIRE STORM programming challenge - Stage 1*

---
## Table of Contents
- Overview
- Requirements
- Build Instructions
- Running the program
- Verification
- Implementation Details

---
## Overview
### What does this program do?
This program receives data packets over TCP on port 5733, and then determines whether the data is operational or not.
Non-operational data is then forwarded to port 5744.
Operational data is collected, stored and arranged to assemble a PDF which is then outputted as "reconstructed.pdf".

---

## Requirements
The following is required to run this program:
- Operating System: Linux (this program was built and tested using Ubuntu 24.04 via WSL)
- Compiler: GCC (g++) with C++17 support (g++ version 15.2.0 was used during development to compile the program for tests)
- This program also requires a terminal environment capable of executing the compilation command

No external C++ libraries are used in this program

---

## Build Instructions
To build the program run the following commands:
```
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp -o build/firestorm
```
This creates a build directory and then builds the program with the executable (named firestorm) being avaible in /build.

---
## Running The Program
To start the program run this command:
```
./build/firestorm
```
The terminal should show that a socket has been created, bound to port 5733 and is now listening for any incoming packets. The program should then output that it is waiting for a client (as shown in the image below).

![start program](readme_images/image.png)

In another terminal window, run the program that would be sending the packets. In this case, I ran the test.py file provided by CoreTech using
```
python3 test.py
```
I ran this command whilst in the fire-storm-main directory, as shown below.

![run firestorm test](readme_images/image-1.png)

The terminal running this program should then receive the packets, and start displaying that it has received data. Once the client stops sending data, the program parses the data - checking for the operational data that use the CTFS custom header - and then either forwards the data to port 5744 or stores the data as a fragment. The program then arranges the framents and writes them to a pdf. The final line should be "Reconstructed PDF file created successfully" as shown in the image below.

![demo](readme_images/image-2.png)

Once the program has ended a PDF named reconstructed.pdf should be present in the main directory.

---

## Verification
This program is verified through testing locally during development and through running the provided CoreTech test files.
### Local Testing

Throughout the development of this program, manual tests were conducted to ensure that the code written worked as expected. These tests included:
- Running the script to check if it would create a socket, bind it to port 5733 and listen for packets
- Sending fake CTFS packets to see if the CTFS packets were being identified
- Sending a mix of non-CTFS packets and CTFS packets, to check if the program stored and assembled a "PDF" out of CTFS data and forwarded the rest to port 5744 (This is shown in the image below)

![testing filtering non operational and operational packets](readme_images/image3.png)

### CoreTech Test

Once it had been confirmed through local testing that the program could cycle through the packets, send non-operational data to port 5744, store operational data and then reconstruct a PDF, the program was then tested using the test files that CoreTech had provided.
The image below shows the first time running the CoreTech test files. 

![failed coretech test](readme_images/image4.png)

The reason for this error happened to be that port 5744 was already in use (due to another terminal having a persistent listener set up on that port) and therefore the test couldn't connect to the port. Once the listener had been deactivated, the test passed - as shown below.

![passed coretech test](readme_images/image5.png)

---

## Implementation Details

This program was implemented in C++17 using POSIX sockets for TCP communication. The program listens on port 5733 and stores the received data in a dynamically sized byte vector before processing it.

Incoming data is checked to identify CTFS records using their magic bytes. Each record contains a 16-byte header, from which both the sequence number and payload length are extracted using big-endian byte order.

CTFS payloads are stored in a `std::map`, which allows the fragments to be ordered by their sequence numbers before they are written to `reconstructed.pdf` in binary mode. Non-CTFS data is forwarded to port 5744 using a separate TCP connection.

This program also includes checks for socket failures, incomplete transmissions and any file-writing errors. 

Additional information about each operation is provided through comments in `src/main.cpp`.
