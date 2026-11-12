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


---
## Running The Program
![alt text](readme_images/image.png)

![alt text](readme_images/image-1.png)

![alt text](readme_images/image-2.png)

---
## Verification


---
## Implementation Details

