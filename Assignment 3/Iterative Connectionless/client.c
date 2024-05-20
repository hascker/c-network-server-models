#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

#define BUFFER_SIZE 4096

void displayMenu();
void sendRequest(SOCKET sockfd, struct sockaddr_in *serverAddress, char *request, char *response);

int main()
{
    // Initialize Winsock
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0)
    {
        printf("WSAStartup failed: %d\n", result);
        return 1;
    }

    // Create a socket
    SOCKET sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sockfd == INVALID_SOCKET)
    {
        printf("Failed to create socket: %ld\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // Set up server address
    struct sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = inet_addr("192.168.100.5"); // Change to server's IP address if different
    serverAddress.sin_port = htons(2000);

    char request[BUFFER_SIZE];
    char response[BUFFER_SIZE];

    // Main client loop
    while (1)
    {
        displayMenu();
        int choice;
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
        case 1:
        {
            int M, X, Z;
            printf("Enter M (number of books): ");
            scanf("%d", &M);
            printf("Enter X (starting line number): ");
            scanf("%d", &X);
            printf("Enter Z (ending line number): ");
            scanf("%d", &Z);
            snprintf(request, BUFFER_SIZE, "DisplayCatalog:%d,%d,%d", M, X, Z);
            sendRequest(sockfd, &serverAddress, request, response);
            printf("Response:\n%s\n", response);
            break;
        }
        case 2:
        {
            char searchString[256];
            printf("Enter the title or ISBN to search: ");
            scanf("%s", searchString);
            snprintf(request, BUFFER_SIZE, "SearchForItem:%s", searchString);
            sendRequest(sockfd, &serverAddress, request, response);
            printf("Response:\n%s\n", response);
            break;
        }
        case 3:
        {
            char title[256], isbn[20];
            int quantity;
            printf("Enter the title of the book: ");
            scanf("%s", title);
            printf("Enter the ISBN of the book: ");
            scanf("%s", isbn);
            printf("Enter the quantity: ");
            scanf("%d", &quantity);
            snprintf(request, BUFFER_SIZE, "PurchaseItem:%s,%s,%d", title, isbn, quantity);
            sendRequest(sockfd, &serverAddress, request, response);
            printf("Response:\n%s\n", response);
            break;
        }
        case 4:
        {
            int orderNumber;
            float amount;
            printf("Enter the order number: ");
            scanf("%d", &orderNumber);
            printf("Enter the amount: ");
            scanf("%f", &amount);
            snprintf(request, BUFFER_SIZE, "PayForItem:%d,%f", orderNumber, amount);
            sendRequest(sockfd, &serverAddress, request, response);
            printf("Response:\n%s\n", response);
            break;
        }
        case 5:
            printf("Exiting...\n");
            closesocket(sockfd);
            WSACleanup();
            return 0;
        default:
            printf("Invalid choice. Please try again.\n");
            break;
        }
    }

    // Clean up and exit
    closesocket(sockfd);
    WSACleanup();
    return 0;
}

void displayMenu()
{
    printf("\n===== Bookstore Menu =====\n");
    printf("1. Display Catalog\n");
    printf("2. Search for a Book\n");
    printf("3. Purchase a Book\n");
    printf("4. Pay for an Order\n");
    printf("5. Exit\n");
}

void sendRequest(SOCKET sockfd, struct sockaddr_in *serverAddress, char *request, char *response)
{
    int serverAddressSize = sizeof(*serverAddress);

    // Send the request to the server
    int bytesSent = sendto(sockfd, request, strlen(request), 0, (struct sockaddr *)serverAddress, serverAddressSize);
    if (bytesSent == SOCKET_ERROR)
    {
        printf("sendto failed: %ld\n", WSAGetLastError());
        return;
    }

    // Receive the response from the server
    int bytesReceived = recvfrom(sockfd, response, BUFFER_SIZE - 1, 0, (struct sockaddr *)serverAddress, &serverAddressSize);
    if (bytesReceived == SOCKET_ERROR)
    {
        printf("recvfrom failed: %ld\n", WSAGetLastError());
        return;
    }

    response[bytesReceived] = '\0'; // Null-terminate the received data
}
