# Engineering Robust TCP & UDP Network Models From Scratch Using C

<div align="center">
  <img alt="C" src="https://img.shields.io/badge/C-00599C?style=for-the-badge&logo=c&logoColor=white"/>
  <img alt="TCP/IP" src="https://img.shields.io/badge/TCP/IP-Network-blue?style=for-the-badge"/>
  <img alt="Sockets" src="https://img.shields.io/badge/Sockets-API-green?style=for-the-badge"/>
</div>

## 📌 Overview
This project showcases low-level system engineering through the implementation of a simulated bookstore order management system over computer networks. It demonstrates a deep understanding of network programming, server architectures, and the Berkeley sockets API in **C**. 

Developed with a security and advanced networking mindset, this repository contains multiple server architectures ranging from basic iterative TCP to complex concurrent, connectionless (UDP) multithreaded systems. It serves as a comprehensive study of how different network models impact application performance, scalability, and security.

## 🏗️ Architectures Implemented

This project is structured into distinct modules, progressively building upon foundational networking concepts to demonstrate scalable and robust architectures:

1. **`01_Local_File_System_App`**: A foundational standalone application demonstrating deep file I/O operations, string manipulation, and custom data parsing algorithms.
2. **`02_Basic_TCP_Iterative`**: A connection-oriented iterative server that handles client requests sequentially. Demonstrates foundational TCP handshakes (SYN, SYN-ACK, ACK) and reliable byte-stream handling.
3. **`03_Advanced_TCP_Iterative`**: A refined connection-oriented server with improved payload management and continuous service loops.
4. **`04_TCP_Concurrent_Multithreaded`**: A high-performance connection-oriented server. It spins up a new operating system thread (`pthread`) for every incoming socket connection, allowing true concurrency and preventing Denial of Service (DoS) due to slow-loris style connection holding.
5. **`05_UDP_Iterative`**: A connectionless implementation showcasing datagram handling, port demultiplexing, and stateless protocol processing using User Datagram Protocol (UDP).
6. **`06_UDP_Concurrent`**: A highly scalable UDP implementation where independent datagrams are processed concurrently, modeling real-world high-throughput services like DNS/SNMP.

## 🛡️ Cybersecurity & Networking Concepts

This repository was designed specifically incorporating critical considerations relevant to network engineering and cybersecurity:
- **Protocol Selection & Trade-offs (TCP vs. UDP)**: Showcasing the architectural differences between reliable, stateful stream channels (TCP) and fast, stateless datagrams (UDP).
- **Concurrency & Resource Exhaustion Mitigation**: The multithreaded TCP implementation highlights the mitigation of single-thread blocking vulnerabilities—a common flaw exploited in application-layer DoS attacks.
- **Memory Management & Buffer Handling**: Using static buffer allocations and rigorous bounds limits (`snprintf`, controlled `recv`) to prevent buffer overflows, a critical vulnerability vector in low-level C network programming.
- **Port Mapping & Sockets Lifecycle**: A deep dive into standard POSIX socket syscalls (`socket()`, `bind()`, `listen()`, `accept()`, `recv()`, `send()`) mapped across diverse operation systems including Linux/WSL, macOS, and Windows (via `ws2_32`).

## 🚀 Build & Run Instructions

This project requires a C compiler (like `gcc`) and the standard networking libraries to build from source code.

### Example: Compiling & Running a Module (Windows / MinGW)
For this example we'll boot the concurrent TCP model:

**1. Start the Server:**
```bash
cd 04_TCP_Concurrent_Multithreaded
gcc server.c -o server.exe -lpthread -lws2_32
./server.exe
```
*(Note: If compiling strictly on Linux or macOS POSIX systems, remove the `-lws2_32` Winsock flag.)*

**2. Start the Client:**
Open a new terminal session.
```bash
cd 04_TCP_Concurrent_Multithreaded
gcc client.c -o client.exe -lws2_32
./client.exe
```

## 👨‍💻 Author
**Abdullahi (hascker)** - Cybersecurity Engineering & Network Architectures  
GitHub: [hascker](https://github.com/hascker)

---
*This repository is built as a testament to rigorous systems programming and sophisticated low-level internet networking competencies.*
