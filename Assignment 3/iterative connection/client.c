#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <stdbool.h>

#pragma comment(lib, "ws2_32.lib")

// Function prototypes
void displayCatalog(SOCKET socketFD, int M, int X, int Z, struct sockaddr_in serverAddress, int serverAddressSize);
void searchForItem(SOCKET socketFD, const char *query, struct sockaddr_in serverAddress, int serverAddressSize);
void purchaseItem(SOCKET socketFD, const char *title, const char *isbn, int quantity, struct sockaddr_in serverAddress, int serverAddressSize);
void payForItem(SOCKET socketFD, int orderNo, float amount, struct sockaddr_in serverAddress, int serverAddressSize);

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
    SOCKET clientSocketFD = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (clientSocketFD == INVALID_SOCKET)
    {
        printf("Failed to create socket: %ld\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // Set up server address and port
    struct sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = inet_addr("192.168.100.5");
    serverAddress.sin_port = htons(2000);

    // User input variables
    char choice;
    char string[256];
    char title[256];
    char isbn[20];
    int M, X, Z, n, orderNo;
    float amount;

    // Main menu loop
    while (true)
    {
        printf("\nMain Menu\n");
        printf("1. Display Catalog\n");
        printf("2. Search for Book\n");
        printf("3. Order Book\n");
        printf("4. Pay for Book\n");
        printf("5. Exit\n");
        printf("Enter your choice: ");
        scanf(" %c", &choice);

        switch (choice)
        {
        // Display catalog option
        case '1':
            printf("Enter M (max books), X (start book no), Z (end book no): ");
            scanf("%d %d %d", &M, &X, &Z);
            displayCatalog(clientSocketFD, M, X, Z, serverAddress, sizeof(serverAddress));
            break;
        // Search for book option
        case '2':
            printf("Enter Title or ISBN: ");
            scanf(" %[^\n]%*c", string);
            searchForItem(clientSocketFD, string, serverAddress, sizeof(serverAddress));
            break;
        // Order book option
        case '3':
            printf("Enter Title: ");
            scanf(" %[^\n]%*c", title);
            printf("Enter ISBN: ");
            scanf("%s", isbn);
            printf("Enter quantity: ");
            scanf("%d", &n);
            purchaseItem(clientSocketFD, title, isbn, n, serverAddress, sizeof(serverAddress));
            break;
        // Pay for book option
        case '4':
            printf("Enter Order No: ");
            scanf("%d", &orderNo);
            printf("Enter Amount: ");
            scanf("%f", &amount);
            payForItem(clientSocketFD, orderNo, amount, serverAddress, sizeof(serverAddress));
            break;
        // Exit option
        case '5':
            printf("Exiting the application.\n");
            closesocket(clientSocketFD);
            WSACleanup();
            return 0;
        // Invalid choice
        default:
            printf("Invalid choice. Please try again.\n");
        }
    }

    // Clean up and exit
    closesocket(clientSocketFD);
    WSACleanup();
    return 0;
}

// Send a request to display the catalog and print the result
void displayCatalog(SOCKET socketFD, int M, int X, int Z, struct sockaddr_in serverAddress, int serverAddressSize)
{
    char request[512];
    snprintf(request, sizeof(request), "DisplayCatalog:%d,%d,%d", M, X, Z);
    sendto(socketFD, request, strlen(request), 0, (struct sockaddr *)&serverAddress, serverAddressSize);

    char buffer[4096];
    int bytesReceived = recvfrom(socketFD, buffer, sizeof(buffer), 0, NULL, NULL);
    if (bytesReceived == SOCKET_ERROR)
    {
        printf("Receive failed: %ld\n", WSAGetLastError());
        return;
    }

    buffer[bytesReceived] = '\0';
    printf("\nDisplay Catalog Result:\n\n%s\n", buffer);
}

// Send a search query to the server and print the result
void searchForItem(SOCKET socketFD, const char *query, struct sockaddr_in serverAddress, int serverAddressSize)
{
    char request[512];
    snprintf(request, sizeof(request), "SearchForItem:%s", query);
    sendto(socketFD, request, strlen(request), 0, (struct sockaddr *)&serverAddress, serverAddressSize);

    char buffer[4096];
    int bytesReceived = recvfrom(socketFD, buffer, sizeof(buffer), 0, NULL, NULL);
    if (bytesReceived == SOCKET_ERROR)
    {
        printf("Receive failed: %ld\n", WSAGetLastError());
        return;
    }

    buffer[bytesReceived] = '\0';
    printf("\nSearch Result:\n\n%s\n", buffer);
}

// Send a purchase request to the server and print the result
void purchaseItem(SOCKET socketFD, const char *title, const char *isbn, int quantity, struct sockaddr_in serverAddress, int serverAddressSize)
{
    char request[512];
    snprintf(request, sizeof(request), "PurchaseItem:%s,%s,%d", title, isbn, quantity);
    sendto(socketFD, request, strlen(request), 0, (struct sockaddr *)&serverAddress, serverAddressSize);

    char buffer[4096];
    int bytesReceived = recvfrom(socketFD, buffer, sizeof(buffer), 0, NULL, NULL);
    if (bytesReceived == SOCKET_ERROR)
    {
        printf("Receive failed: %ld\n", WSAGetLastError());
        return;
    }

    buffer[bytesReceived] = '\0';
    printf("\nPurchase Result:\n\n%s\n", buffer);
}

// Send a payment request to the server and print the result
void payForItem(SOCKET socketFD, int orderNo, float amount, struct sockaddr_in serverAddress, int serverAddressSize)
{
    char request[512];
    snprintf(request, sizeof(request), "PayForItem:%d,%f", orderNo, amount);
    sendto(socketFD, request, strlen(request), 0, (struct sockaddr *)&serverAddress, serverAddressSize);

    char buffer[4096];
    int bytesReceived = recvfrom(socketFD, buffer, sizeof(buffer), 0, NULL, NULL);
    if (bytesReceived == SOCKET_ERROR)
    {
        printf("Receive failed: %ld\n", WSAGetLastError());
        return;
    }

    buffer[bytesReceived] = '\0';
    printf("\nPayment Result:\n\n%s\n", buffer);
}
