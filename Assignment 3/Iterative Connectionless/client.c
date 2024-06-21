#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>     // For close()
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 4096

void displayMenu();
void sendRequest(int sockfd, struct sockaddr_in *serverAddress, char *request, char *response);

int main()
{
    int sockfd;
    struct sockaddr_in serverAddress;

    // Create a socket
    sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sockfd < 0)
    {
        perror("Failed to create socket");
        return 1;
    }

    // Set up server address
    serverAddress.sin_family = AF_INET;
    inet_aton("192.168.100.5", &serverAddress.sin_addr); // Change IP address if necessary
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
            close(sockfd);
            return 0;
        default:
            printf("Invalid choice. Please try again.\n");
            break;
        }
    }

    // Clean up and exit
    close(sockfd);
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

void sendRequest(int sockfd, struct sockaddr_in *serverAddress, char *request, char *response)
{
    socklen_t serverAddressSize = sizeof(*serverAddress);

    // Send the request to the server
    int bytesSent = sendto(sockfd, request, strlen(request), 0, (struct sockaddr *)serverAddress, serverAddressSize);
    if (bytesSent < 0)
    {
        perror("sendto failed");
        return;
    }

    // Receive the response from the server
    int bytesReceived = recvfrom(sockfd, response, BUFFER_SIZE - 1, 0, (struct sockaddr *)serverAddress, &serverAddressSize);
    if (bytesReceived < 0)
    {
        perror("recvfrom failed");
        return;
    }

    response[bytesReceived] = '\0'; // Null-terminate the received data
}
