#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <stdbool.h>
#include <ctype.h>
#include <pthread.h>

#pragma comment(lib, "ws2_32.lib")

#define MAX_BOOKS 100
#define BUFFER_SIZE 4096

typedef struct {
    int orderNumber;
    char title[256];
    char isbn[20];
    int quantity;
} Order;

Order orders[MAX_BOOKS];
int orderCount = 0;

typedef struct {
    SOCKET sockfd;
    struct sockaddr_in clientAddress;
    char buffer[BUFFER_SIZE];
} ClientRequest;

// Function declarations
void displayCatalog(int M, int X, int Z, SOCKET sockfd, struct sockaddr_in *clientAddress);
char* searchBook(const char *string);
char* orderBook(const char *title, const char *isbn, int n);
char* payForBook(int orderno, float amount);
void* handleClientRequest(void *arg);
void sendResponse(SOCKET sockfd, struct sockaddr_in *clientAddress, char *response);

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
    serverAddress.sin_port = htons(2000);

    // Bind the socket
    result = bind(sockfd, (struct sockaddr*)&serverAddress, sizeof(serverAddress));
    if (result == SOCKET_ERROR) {
        printf("Bind failed: %ld\n", WSAGetLastError());
        closesocket(sockfd);
        WSACleanup();
        return 1;
    }

    printf("Server is listening on port 2000...\n");

    // Main server loop to handle incoming requests
    while (true) {
        struct sockaddr_in clientAddress;
        int clientAddressSize = sizeof(clientAddress);
        char buffer[BUFFER_SIZE];

        int bytesReceived = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0, (struct sockaddr*)&clientAddress, &clientAddressSize);
        if (bytesReceived == SOCKET_ERROR) {
            printf("recvfrom failed: %ld\n", WSAGetLastError());
            continue;
        }

        buffer[bytesReceived] = '\0'; // Null-terminate the received data

        ClientRequest *clientRequest = (ClientRequest *)malloc(sizeof(ClientRequest));
        clientRequest->sockfd = sockfd;
        clientRequest->clientAddress = clientAddress;
        strcpy(clientRequest->buffer, buffer);

        pthread_t thread;
        pthread_create(&thread, NULL, handleClientRequest, (void *)clientRequest);
        pthread_detach(thread); // Detach the thread to allow independent operation
    }

    // Cleanup
    closesocket(sockfd);
    WSACleanup();
    return 0;
}

// Function to handle client requests in a separate thread
void* handleClientRequest(void *arg) {
    ClientRequest *clientRequest = (ClientRequest *)arg;
    SOCKET sockfd = clientRequest->sockfd;
    struct sockaddr_in clientAddress = clientRequest->clientAddress;
    char *buffer = clientRequest->buffer;

    if (strncmp(buffer, "DisplayCatalog:", strlen("DisplayCatalog:")) == 0) {
        int M, X, Z;
        sscanf(buffer + strlen("DisplayCatalog:"), "%d,%d,%d", &M, &X, &Z);
        displayCatalog(M, X, Z, sockfd, &clientAddress);
    } else if (strncmp(buffer, "SearchForItem:", strlen("SearchForItem:")) == 0) {
        char *result = searchBook(buffer + strlen("SearchForItem:"));
        sendResponse(sockfd, &clientAddress, result);
        free(result);
    } else if (strncmp(buffer, "PurchaseItem:", strlen("PurchaseItem:")) == 0) {
        char title[256], isbn[20];
        int quantity;
        sscanf(buffer + strlen("PurchaseItem:"), "%[^,],%[^,],%d", title, isbn, &quantity);
        char *orderDetails = orderBook(title, isbn, quantity);
        sendResponse(sockfd, &clientAddress, orderDetails);
        free(orderDetails);
    } else if (strncmp(buffer, "PayForItem:", strlen("PayForItem:")) == 0) {
        int orderNo;
        float amount;
        sscanf(buffer + strlen("PayForItem:"), "%d,%f", &orderNo, &amount);
        char *result = payForBook(orderNo, amount);
        sendResponse(sockfd, &clientAddress, result);
        free(result);
    } else {
        char *errorMsg = "Invalid request.";
        sendResponse(sockfd, &clientAddress, errorMsg);
    }

    free(clientRequest);
    return NULL;
}

void sendResponse(SOCKET sockfd, struct sockaddr_in *clientAddress, char *response) {
    int clientAddressSize = sizeof(*clientAddress);
    sendto(sockfd, response, strlen(response), 0, (struct sockaddr*)clientAddress, clientAddressSize);
}

// Display catalog to the client
void displayCatalog(int M, int X, int Z, SOCKET sockfd, struct sockaddr_in *clientAddress) {
    printf("\n Display Catalog Requested...\n");
    // Open the books.txt file
    FILE *file = fopen("books.txt", "r");
    if (file == NULL) {
        char *errorMsg = "Failed to open file.\n";
        sendResponse(sockfd, clientAddress, errorMsg);
        return;
    }

    char header[1024];
    fgets(header, sizeof(header), file); // Read the header line

    char line[1024];
    int count = 0, lineNum = 0;
    char catalog[BUFFER_SIZE] = "";

    // Read lines from the file
    while (fgets(line, sizeof(line), file) != NULL) {
        lineNum++;
        if (lineNum >= X && lineNum <= Z) { // Check if the line is within the specified range
            if (count == 0) {
                strcat(catalog, header); // Add the header to the catalog string
            }
            strcat(catalog, line); // Add the line to the catalog string
            count++;
            if (count >= M) {
                break; // Stop if the maximum number of books is reached
            }
        }
    }

    fclose(file); // Close the file

    sendResponse(sockfd, clientAddress, catalog); // Send the catalog to the client
    printf("Display Catalog Result Returned.\n");
}

// Search for a book in the catalog
char* searchBook(const char *string) {
    printf("\nSearching For Book: %s\n", string);
    // Open the books.txt file
    FILE *file = fopen("books.txt", "r");
    if (file == NULL) {
        return strdup("Failed to open file.");
    }

    char header[1024];
    fgets(header, sizeof(header), file); // Read the header line

    char *result = (char *)malloc(1024 * sizeof(char));
    if (result == NULL) {
        fclose(file);
        return strdup("Memory allocation failed.");
    }

    char line[1024];
    bool found = false;
    bool searchByISBN = isdigit(string[0]); // Determine if the search is by ISBN

    // Read lines from the file
    while (fgets(line, sizeof(line), file) != NULL) {
        char lineCopy[1024];
        strcpy(lineCopy, line);

        if (searchByISBN) {
            strcpy(lineCopy, line);
            char *token = strtok(lineCopy, " \t\n");
            int columnIndex = 0;
            bool isbnMatch = false;

            // Tokenize the line and check for ISBN match
            while (token != NULL) {
                if (columnIndex == 3 && strcmp(token, string) == 0) {
                    isbnMatch = true;
                    break;
                }
                token = strtok(NULL, " \t\n");
                columnIndex++;
            }
            if (isbnMatch) {
                found = true;
                strcpy(result, line);
                break;
            }
        } else {
            if (strstr(line, string) != NULL) { // Check for title match
                found = true;
                strcpy(result, line);
                break;
            }
        }
    }

    fclose(file); // Close the file

    if (found) {
        char *finalResult = (char *)malloc((strlen(header) + strlen(result) + 1) * sizeof(char));
        if (finalResult == NULL) {
            free(result);
            return strdup("Memory allocation failed.");
        }
        strcpy(finalResult, header); // Copy the header to the result
        strcat(finalResult, result); // Add the found line to the result
        free(result);
        return finalResult;
    } else {
        free(result);
        return strdup("Item not found.");
    }
}

// Place an order for a book
char* orderBook(const char *title, const char *isbn, int n) {
    printf("\nOrderBook: Title: %s, ISBN: %s, Quantity: %d\n", title, isbn, n);

    if (orderCount >= MAX_BOOKS) {
        return strdup("Order limit reached.");
    }

    Order newOrder;
    newOrder.orderNumber = orderCount + 1;
    strcpy(newOrder.title, title);
    strcpy(newOrder.isbn, isbn);
    newOrder.quantity = n;

    orders[orderCount] = newOrder;
    orderCount++;

    char *response = (char *)malloc(BUFFER_SIZE * sizeof(char));
    if (response == NULL) {
        return strdup("Memory allocation failed.");
    }

    snprintf(response, BUFFER_SIZE, "Order placed successfully. Order Number: %d", newOrder.orderNumber);
    return response;
}

// Pay for an order
char* payForBook(int orderno, float amount) {
    printf("\nPay For Book: Order Number: %d, Amount: %.2f\n", orderno, amount);

    for (int i = 0; i < orderCount; i++) {
        if (orders[i].orderNumber == orderno) {
            char *response = (char *)malloc(BUFFER_SIZE * sizeof(char));
            if (response == NULL) {
                return strdup("Memory allocation failed.");
            }
            snprintf(response, BUFFER_SIZE, "Payment of %.2f received for Order Number: %d", amount, orderno);
            return response;
        }
    }

    return strdup("Invalid order number.");
}
