#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

#define BUFFER_SIZE 4096

void sendRequest(SOCKET sockfd, struct sockaddr_in *serverAddress, char *request);
void receiveResponse(SOCKET sockfd);

int main() {
    // Initialize Winsock
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        printf("WSAStartup failed: %d\n", result);
        return 1;
    }

    // Create a socket
    SOCKET sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sockfd == INVALID_SOCKET) {
        printf("Failed to create socket: %ld\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // Set up server address
    struct sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = inet_addr("192.168.100.5"); // Server IP address
    serverAddress.sin_port = htons(2000); // Server port


    while (1) {
        printf("\nSelect an option:\n");
        printf("1. Display Catalog\n");
        printf("2. Search For Item\n");
        printf("3. Purchase Item\n");
        printf("4. Pay For Item\n");
        printf("5. Exit\n");
        printf("Choice: ");

        int choice;
        scanf("%d", &choice);

        char request[BUFFER_SIZE];
        memset(request, 0, sizeof(request));

        switch (choice) {
            case 1: {
                int M, X, Z;
                printf("Enter M (number of books): ");
                scanf("%d", &M);
                printf("Enter X (start line number): ");
                scanf("%d", &X);
                printf("Enter Z (end line number): ");
                scanf("%d", &Z);
                snprintf(request, sizeof(request), "DisplayCatalog:%d,%d,%d", M, X, Z);
                break;
            }
            case 2: {
                char searchString[256];
                printf("Enter the book title or ISBN to search: ");
                scanf(" %[^\n]", searchString);
                snprintf(request, sizeof(request), "SearchForItem:%s", searchString);
                break;
            }
            case 3: {
                char title[256], isbn[20];
                int quantity;
                printf("Enter the book title: ");
                scanf(" %[^\n]", title);
                printf("Enter the book ISBN: ");
                scanf("%s", isbn);
                printf("Enter the quantity: ");
                scanf("%d", &quantity);
                snprintf(request, sizeof(request), "PurchaseItem:%s,%s,%d", title, isbn, quantity);
                break;
            }
            case 4: {
                int orderNo;
                float amount;
                printf("Enter the order number: ");
                scanf("%d", &orderNo);
                printf("Enter the payment amount: ");
                scanf("%f", &amount);
                snprintf(request, sizeof(request), "PayForItem:%d,%.2f", orderNo, amount);
                break;
            }
            case 5:
                closesocket(sockfd);
                WSACleanup();
                return 0;
            default:
                printf("Invalid choice. Please try again.\n");
                continue;
        }

        sendRequest(sockfd, &serverAddress, request);
        receiveResponse(sockfd);
    }

    // Cleanup
    closesocket(sockfd);
    WSACleanup();
    return 0;
}

void sendRequest(SOCKET sockfd, struct sockaddr_in *serverAddress, char *request) {
    int serverAddressSize = sizeof(*serverAddress);
    int bytesSent = sendto(sockfd, request, strlen(request), 0, (struct sockaddr*)serverAddress, serverAddressSize);
    if (bytesSent == SOCKET_ERROR) {
        printf("sendto failed: %ld\n", WSAGetLastError());
    } else {
        printf("Request sent: %s\n", request);
    }
}

void receiveResponse(SOCKET sockfd) {
    struct sockaddr_in serverAddress;
    int serverAddressSize = sizeof(serverAddress);
    char buffer[BUFFER_SIZE];

    int bytesReceived = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0, (struct sockaddr*)&serverAddress, &serverAddressSize);
    if (bytesReceived == SOCKET_ERROR) {
        printf("recvfrom failed: %ld\n", WSAGetLastError());
    } else {
        buffer[bytesReceived] = '\0'; // Null-terminate the received data
        printf("Response received:\n%s\n", buffer);
    }
}
