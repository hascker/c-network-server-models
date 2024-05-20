#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

#define MAX_BOOKS 100
#define BUFFER_SIZE 4096

typedef struct
{
    int orderNumber;
    char title[256];
    char isbn[20];
    int quantity;
} Order;

Order orders[MAX_BOOKS];
int orderCount = 0;

// Function declarations
void displayCatalog(int M, int X, int Z, char *response);
char *searchBook(const char *string);
char *orderBook(const char *title, const char *isbn, int n);
char *payForBook(int orderno, float amount);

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
    SOCKET serverSocketFD = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (serverSocketFD == INVALID_SOCKET)
    {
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
    result = bind(serverSocketFD, (struct sockaddr *)&serverAddress, sizeof(serverAddress));
    if (result == SOCKET_ERROR)
    {
        printf("Bind failed: %ld\n", WSAGetLastError());
        closesocket(serverSocketFD);
        WSACleanup();
        return 1;
    }

    printf("Server is running and waiting for requests...\n");

    // Main server loop
    while (true)
    {
        struct sockaddr_in clientAddress;
        int clientAddressSize = sizeof(clientAddress);
        char buffer[BUFFER_SIZE];
        char response[BUFFER_SIZE];

        // Receive a request from the client
        int bytesReceived = recvfrom(serverSocketFD, buffer, BUFFER_SIZE - 1, 0, (struct sockaddr *)&clientAddress, &clientAddressSize);
        if (bytesReceived == SOCKET_ERROR)
        {
            printf("recvfrom failed: %ld\n", WSAGetLastError());
            continue;
        }

        buffer[bytesReceived] = '\0'; // Null-terminate the received data

        printf("Received request: %s\n", buffer);

        // Process the request and generate a response
        if (strncmp(buffer, "DisplayCatalog:", 15) == 0)
        {
            int M, X, Z;
            sscanf(buffer + 15, "%d,%d,%d", &M, &X, &Z);
            displayCatalog(M, X, Z, response);
        }
        else if (strncmp(buffer, "SearchForItem:", 14) == 0)
        {
            char *result = searchBook(buffer + 14);
            strncpy(response, result, BUFFER_SIZE - 1);
            free(result);
        }
        else if (strncmp(buffer, "PurchaseItem:", 13) == 0)
        {
            char title[256], isbn[20];
            int quantity;
            sscanf(buffer + 13, "%[^,],%[^,],%d", title, isbn, &quantity);
            char *orderDetails = orderBook(title, isbn, quantity);
            strncpy(response, orderDetails, BUFFER_SIZE - 1);
            free(orderDetails);
        }
        else if (strncmp(buffer, "PayForItem:", 11) == 0)
        {
            int orderNo;
            float amount;
            sscanf(buffer + 11, "%d,%f", &orderNo, &amount);
            char *result = payForBook(orderNo, amount);
            strncpy(response, result, BUFFER_SIZE - 1);
            free(result);
        }
        else
        {
            snprintf(response, BUFFER_SIZE, "Invalid request.");
        }

        // Send the response back to the client
        int bytesSent = sendto(serverSocketFD, response, strlen(response), 0, (struct sockaddr *)&clientAddress, clientAddressSize);
        if (bytesSent == SOCKET_ERROR)
        {
            printf("sendto failed: %ld\n", WSAGetLastError());
        }
        else
        {
            printf("Sent response: %s\n", response);
        }
    }

    // Clean up and exit
    closesocket(serverSocketFD);
    WSACleanup();
    return 0;
}

// Display catalog to the client
void displayCatalog(int M, int X, int Z, char *response)
{
    printf("\n Display Catalog Requested...\n");
    // Open the books.txt file
    FILE *file = fopen("books.txt", "r");
    if (file == NULL)
    {
        snprintf(response, BUFFER_SIZE, "Failed to open file.\n");
        return;
    }

    char header[1024];
    fgets(header, sizeof(header), file); // Read the header line

    char line[1024];
    int count = 0, lineNum = 0;
    response[0] = '\0'; // Clear the response buffer

    // Read lines from the file
    while (fgets(line, sizeof(line), file) != NULL)
    {
        lineNum++;
        if (lineNum >= X && lineNum <= Z)
        { // Check if the line is within the specified range
            if (count == 0)
            {
                strncat(response, header, BUFFER_SIZE - strlen(response) - 1); // Add the header to the response string
            }
            strncat(response, line, BUFFER_SIZE - strlen(response) - 1); // Add the line to the response string
            count++;
            if (count >= M)
            {
                break; // Stop if the maximum number of books is reached
            }
        }
    }

    fclose(file); // Close the file

    printf("Display Catalog Result Returned.\n");
}

// Search for a book in the catalog
char *searchBook(const char *string)
{
    printf("\nSearching For Book: %s\n", string);
    // Open the books.txt file
    FILE *file = fopen("books.txt", "r");
    if (file == NULL)
    {
        return strdup("Failed to open file.");
    }

    char header[1024];
    fgets(header, sizeof(header), file); // Read the header line

    char *result = (char *)malloc(1024 * sizeof(char));
    if (result == NULL)
    {
        fclose(file);
        return strdup("Memory allocation failed.");
    }

    char line[1024];
    bool found = false;
    bool searchByISBN = isdigit(string[0]); // Determine if the search is by ISBN

    // Read lines from the file
    while (fgets(line, sizeof(line), file) != NULL)
    {
        char lineCopy[1024];
        strcpy(lineCopy, line);

        if (searchByISBN)
        {
            strcpy(lineCopy, line);
            char *token = strtok(lineCopy, " \t\n");
            int columnIndex = 0;
            bool isbnMatch = false;

            // Tokenize the line and check for ISBN match
            while (token != NULL)
            {
                if (columnIndex == 3 && strcmp(token, string) == 0)
                {
                    isbnMatch = true;
                    break;
                }
                token = strtok(NULL, " \t\n");
                columnIndex++;
            }
            if (isbnMatch)
            {
                found = true;
                strcpy(result, line);
                break;
            }
        }
        else
        {
            if (strstr(line, string) != NULL)
            { // Check for title match
                found = true;
                strcpy(result, line);
                break;
            }
        }
    }

    fclose(file); // Close the file

    if (found)
    {
        char *finalResult = (char *)malloc((strlen(header) + strlen(result) + 1) * sizeof(char));
        if (finalResult == NULL)
        {
            free(result);
            return strdup("Memory allocation failed.");
        }
        strcpy(finalResult, header); // Copy the header to the result
        strcat(finalResult, result); // Add the found line to the result
        free(result);
        return finalResult;
    }
    else
    {
        free(result);
        return strdup("Item not found.");
    }
}

// Place an order for a book
char *orderBook(const char *title, const char *isbn, int n)
{
    printf("\nOrdering Book: %s", title);

    char *itemDetails = searchBook(title); // Search for the book
    char *copyItemDetails = strdup(itemDetails);

    // Extract Cost
    float cost = 0.0;
    char *token = strtok(copyItemDetails, "\n"); // Skip the header by tokenizing until the first newline character
    token = strtok(NULL, "\n"); // Move to the second line
    token = strtok(token, " ");

    for (int i = 0; i < 5; i++)
    {                              // Skip the first five tokens
        token = strtok(NULL, " "); // Move to the next token
        if (token == NULL)
        {
            break;
        }
    }
    if (token != NULL)
    {
        cost = atof(token); // Convert the token to a float
    }
    else
    {
        cost = -1.0;
    }

    // Check if the book exists in the catalog
    if (strcmp(itemDetails, "Item not found.") == 0 || cost == -1)
    {
        free(itemDetails);
        return strdup("Order failed. Item not found.");
    }

    // Create a new order
    Order newOrder;
    newOrder.orderNumber = orderCount + 1;
    strncpy(newOrder.title, title, sizeof(newOrder.title) - 1);
    strncpy(newOrder.isbn, isbn, sizeof(newOrder.isbn) - 1);
    newOrder.quantity = n;

    // Add the new order to the orders array
    orders[orderCount] = newOrder;
    orderCount++;

    // Generate the order confirmation message
    char *orderConfirmation = (char *)malloc(1024 * sizeof(char));
    snprintf(orderConfirmation, 1024, "Order placed successfully.\nOrder Number: %d\nTitle: %s\nISBN: %s\nQuantity: %d\nCost: $%.2f\n",
             newOrder.orderNumber, newOrder.title, newOrder.isbn, newOrder.quantity, n * cost);

    printf("\nOrder Placed: %s", title);

    free(itemDetails);
    free(copyItemDetails);

    return orderConfirmation;
}

// Process payment for an order
char *payForBook(int orderno, float amount)
{
    printf("\nPayment Received For Order No.: %d", orderno);

    // Search for the order with the specified order number
    for (int i = 0; i < orderCount; i++)
    {
        if (orders[i].orderNumber == orderno)
        {
            float totalCost = orders[i].quantity * amount;
            char *paymentConfirmation = (char *)malloc(1024 * sizeof(char));
            snprintf(paymentConfirmation, 1024, "Payment received successfully.\nOrder Number: %d\nTitle: %s\nISBN: %s\nQuantity: %d\nTotal Cost: $%.2f\n",
                     orders[i].orderNumber, orders[i].title, orders[i].isbn, orders[i].quantity, totalCost);
            printf("\nPayment Processed for Order No.: %d\n", orderno);
            return paymentConfirmation;
        }
    }

    // Order not found
    return strdup("Payment failed. Order not found.");
}
