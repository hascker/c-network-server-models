#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>     // For close()
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_BOOKS 100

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
void displayCatalog(int M, int X, int Z, struct sockaddr_in clientAddress, socklen_t clientAddressSize, int serverSocketFD);
char *searchBook(const char *string);
char *orderBook(const char *title, const char *isbn, int n);
char *payForBook(int orderno, float amount);

int main()
{
    int serverSocketFD;
    struct sockaddr_in serverAddress;

    // Initialize Winsock (not needed for Unix-like systems)
    // WSADATA wsaData;
    // int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    // if (result != 0)
    // {
    //     printf("WSAStartup failed: %d\n", result);
    //     return 1;
    // }

    // Create a socket
    serverSocketFD = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (serverSocketFD < 0)
    {
        perror("Failed to create socket");
        return 1;
    }

    // Set up server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;  // Bind to any available interface
    serverAddress.sin_port = htons(2000);         // Set the port to 2000

    // Bind the socket
    if (bind(serverSocketFD, (struct sockaddr *)&serverAddress, sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSocketFD);
        return 1;
    }

    printf("Server is listening on port 2000...\n");

    // Accept and handle client requests
    while (true)
    {
        struct sockaddr_in clientAddress;
        socklen_t clientAddressSize = sizeof(clientAddress);
        char buffer[1024];
        int bytesReceived = recvfrom(serverSocketFD, buffer, sizeof(buffer), 0, (struct sockaddr *)&clientAddress, &clientAddressSize);
        if (bytesReceived < 0)
        {
            perror("Receive failed");
            continue;
        }

        buffer[bytesReceived] = '\0';

        // Process client requests
        if (strncmp(buffer, "DisplayCatalog:", strlen("DisplayCatalog:")) == 0)
        {
            int M, X, Z;
            sscanf(buffer + strlen("DisplayCatalog:"), "%d,%d,%d", &M, &X, &Z);
            displayCatalog(M, X, Z, clientAddress, clientAddressSize, serverSocketFD);
        }
        // Handle other request types similarly...
    }

    // Close the server socket and cleanup
    close(serverSocketFD);
    // WSACleanup(); // For Windows, not needed for Unix-like systems
    return 0;
}

// Display catalog to the client
void displayCatalog(int M, int X, int Z, struct sockaddr_in clientAddress, socklen_t clientAddressSize, int serverSocketFD)
{
    printf("\n Display Catalog Requested...\n");
    FILE *file = fopen("books.txt", "r");
    if (file == NULL)
    {
        char *errorMsg = "Failed to open file.\n";
        sendto(serverSocketFD, errorMsg, strlen(errorMsg), 0, (struct sockaddr *)&clientAddress, clientAddressSize);
        return;
    }

    char header[1024];
    fgets(header, sizeof(header), file); // Read the header line

    char line[1024];
    int count = 0, lineNum = 0;
    char catalog[4096] = "";

    while (fgets(line, sizeof(line), file) != NULL)
    {
        lineNum++;
        if (lineNum >= X && lineNum <= Z)
        {
            if (count == 0)
            {
                strcat(catalog, header); // Add the header to the catalog string
            }
            strcat(catalog, line); // Add the line to the catalog string
            count++;
            if (count >= M)
            {
                break; // Stop if the maximum number of books is reached
            }
        }
    }

    fclose(file); // Close the file

    sendto(serverSocketFD, catalog, strlen(catalog), 0, (struct sockaddr *)&clientAddress, clientAddressSize); // Send the catalog to the client
    printf("Display Catalog Result Returned.\n");
}

// Search for a book in the catalog
char *searchBook(const char *string)
{
    printf("\nSearching For Book: %s\n", string);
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
    bool searchByISBN = isdigit(string[0]);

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
            {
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
        strcpy(finalResult, header);
        strcat(finalResult, result);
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
    printf("\nOrdering Book: %s\n", title);

    char *itemDetails = searchBook(title);
    char *itemCopy = strdup(itemDetails);

    float cost = 0.0;
    char *token = strtok(itemCopy, "\n");
    token = strtok(NULL, "\n");
    token = strtok(token, " ");

    for (int i = 0; i < 5; i++)
    {
        token = strtok(NULL, " ");
        if (token == NULL)
        {
            break;
        }
    }

    if (token != NULL)
    {
        cost = atof(token);
    }

    float totalAmount = n * cost;

    if (strcmp(itemDetails, "Item not found.") == 0)
    {
        free(itemDetails);
        return strdup("Item not found.");
    }

    Order newOrder;
    newOrder.orderNumber = orderCount + 1;
    strcpy(newOrder.title, title);
    strcpy(newOrder.isbn, isbn);
    newOrder.quantity = n;

    orders[orderCount] = newOrder;
    orderCount++;

    char *orderDetails = (char *)malloc(2048 * sizeof(char));
    if (orderDetails == NULL)
    {
        free(itemDetails);
        return strdup("Memory allocation failed.");
    }

    snprintf(orderDetails, 2048, "%s\nQuantity: %d\nTotal Amount: $%.2f\nOrder placed successfully. Order No: %d\n",
             itemDetails, n, totalAmount, newOrder.orderNumber);

    free(itemDetails);
    return orderDetails;
}

// Process payment for a book order
char *payForBook(int orderno, float amount)
{
    printf("\nPaying for Order Number: %d\n", orderno);
    for (int i = 0; i < orderCount; i++)
    {
        if (orders[i].orderNumber == orderno)
        {
            char *message = (char *)malloc(1024 * sizeof(char));
            if (message == NULL)
            {
                return strdup("Memory allocation failed.");
            }
            snprintf(message, 1024, "Payment successful for Order No: %d.\nAmount: $%.2f.\nShipment will take place in 2 days. Expected arrival in 7 days.",
                     orderno, amount);
            return message;
        }
    }
    return strdup("Order number not found.");
}
