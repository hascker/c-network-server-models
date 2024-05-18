#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h> 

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

void displayCatalog(int M, int X, int Z)
{
    FILE *file = fopen("books.txt", "r");
    if (file == NULL)
    {
        printf("Failed to open file.\n");
        return;
    }

    char header[1024];
    fgets(header, sizeof(header), file);

    char line[1024];
    int count = 0, lineNum = 0;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        lineNum++;
        if (lineNum >= X && lineNum <= Z)
        {
            if (count == 0)
            {
                printf("%s", header);
            }
            printf("%s", line);
            count++;
            if (count >= M)
            {
                break;
            }
        }
    }

    fclose(file);
}


char* searchBook(const char *string) {
    FILE *file = fopen("books.txt", "r");
    if (file == NULL) {
        printf("Failed to open file.\n");
        return "Failed to open file.";
    }

    char header[1024];
    fgets(header, sizeof(header), file);

    char *result = (char *)malloc(1024 * sizeof(char));
    if (result == NULL) {
        printf("Memory allocation failed.\n");
        fclose(file);
        return "Memory allocation failed.";
    }

    char line[1024];
    bool found = false;
    bool searchByISBN = isdigit(string[0]);

    while (fgets(line, sizeof(line), file) != NULL) {
        char lineCopy[1024];
        strcpy(lineCopy, line);

        if (searchByISBN) {
            // Recreate lineCopy for tokenization
            strcpy(lineCopy, line);
            char *token = strtok(lineCopy, " \t\n");
            int columnIndex = 0;
            bool isbnMatch = false;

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
            if (strstr(line, string) != NULL) {
                found = true;
                strcpy(result, line);
                break;
            }
        }
    }

    fclose(file);

    if (found) {
        char *finalResult = (char *)malloc((strlen(header) + strlen(result) + 1) * sizeof(char));
        if (finalResult == NULL) {
            printf("Memory allocation failed.\n");
            free(result);
            return "Memory allocation failed.";
        }
        strcpy(finalResult, header);
        strcat(finalResult, result);
        free(result);
        return finalResult;
    } else {
        free(result);
        return "Item not found.";
    }
}

int orderBook(const char *title, const char *isbn, int n)
{
    char *itemDetails = searchBook(title);
    if (strcmp(itemDetails, "Item not found.") == 0)
    {
        free(itemDetails);
        return -1;
    }

    Order newOrder;
    newOrder.orderNumber = orderCount + 1;
    strcpy(newOrder.title, title);
    strcpy(newOrder.isbn, isbn);
    newOrder.quantity = n;

    orders[orderCount] = newOrder;
    orderCount++;

    printf("%s\nQuantity: %d\nTotal Amount: $%.2f\nOrder placed successfully. Order No: %d\n", itemDetails, n, n * 200.0, newOrder.orderNumber); // Assuming each book costs $200 for this example

    free(itemDetails);
    return newOrder.orderNumber;
}

char *payForBook(int orderno, float amount)
{
    for (int i = 0; i < orderCount; i++)
    {
        if (orders[i].orderNumber == orderno)
        {
            char *message = (char *)malloc(1024 * sizeof(char));
            if (message == NULL)
            {
                return "Memory allocation failed.";
            }
            snprintf(message, 1024, "Payment successful for Order No: %d.\nAmount: $%.2f.\nShipment will take place in 2 days. Expected arrival in 7 days.", orderno, amount);
            return message;
        }
    }
    return "Order number not found.";
}

int main()
{
    char choice;
    char string[256];
    char title[256];
    char isbn[20];
    int M, X, Z, n, orderNo;
    float amount;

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
        case '1':
            printf("Enter M (max books), X (start book no), Z (end book no): ");
            scanf("%d %d %d", &M, &X, &Z);
            displayCatalog(M, X, Z);
            break;
        case '2':
            printf("Enter Title or ISBN: ");
            scanf(" %[^\n]%*c", string);
            //searchBook(string);
            printf("%s\n", searchBook(string));
            break;
        case '3':
            printf("Enter Title: ");
            scanf(" %[^\n]%*c", title);
            printf("Enter ISBN: ");
            scanf("%s", isbn);
            printf("Enter quantity: ");
            scanf("%d", &n);
            orderNo = orderBook(title, isbn, n);
            if (orderNo == -1)
            {
                printf("Item not found.\n");
            }
            break;
        case '4':
            printf("Enter Order No: ");
            scanf("%d", &orderNo);
            printf("Enter Amount: ");
            scanf("%f", &amount);
            printf("%s\n", payForBook(orderNo, amount));
            break;
        case '5':
            printf("Exiting the application.\n");
            return 0;
        default:
            printf("Invalid choice. Please try again.\n");
        }
    }
}
