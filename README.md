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
This program intercepts packets incoming over TCP on port 5733, and then determines whether the data is operational or not.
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

![alt text](readme_images/image.png)

In another terminal window, run the program that would be sending the packets. In this case, I ran the test.py file provided by CoreTech using
```
python3 test.py
```
I ran this command whilst in the fire-storm-main directory, as shown below.

![alt text](readme_images/image-1.png)

The terminal running this program should then recieve the packets, and start displaying that it has recieved data. Once the client stops sending data, the program parses the data - checking for the operational data that use the CTFS custom header - and then either forwards the data to port 5744 or stores the data as a fragment. The program then arranges the framents and writes them to a pdf. The final line should be "Reconstructed PDF file created successfully" as shown in the image below.

![alt text](readme_images/image-2.png)

Once the program has ended a PDF named reconstructed.pdf should be present in the main directory.

---

## Verification


---
## Implementation Details

