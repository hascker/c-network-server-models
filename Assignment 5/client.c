#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <stdbool.h>

#pragma comment(lib, "ws2_32.lib")


int main() {
    // Initialize Winsock
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        printf("WSAStartup failed: %d\n", result);
        return 1;
    }

    // Create a socket
    SOCKET clientSocketFD = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (clientSocketFD == INVALID_SOCKET) {
        printf("Failed to create socket: %ld\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // Set up server address and port
    struct sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = inet_addr("216.58.205.46");
    serverAddress.sin_port = htons(80);

    // Connect to the server
    result = connect(clientSocketFD, (struct sockaddr *)&serverAddress, sizeof(serverAddress));
    if (result == SOCKET_ERROR) {
        printf("Connect failed: %ld\n", WSAGetLastError());
        closesocket(clientSocketFD);
        WSACleanup();
        return 1;
    }

    char* message;
    message = "GET / HTTP/1.1\r\nHost: www.google.com\r\nConnection: close\r\n\r\n";
    //message = "GET \\ HTTP/1.1\r\nHost:google.com\r\n\r\n";
    send(clientSocketFD, message, strlen(message), 0);

    char buffer[4096];
    int bytesReceived = recv(clientSocketFD, buffer, sizeof(buffer), 0);
    if (bytesReceived == SOCKET_ERROR) {
        printf("Receive failed: %ld\n", WSAGetLastError());
        return 1;
    }

    buffer[bytesReceived] = '\0';
    printf("\nResult:\n\n%s\n", buffer);

  
    // Clean up and exit
    closesocket(clientSocketFD);
    WSACleanup();
    return 0;
}

