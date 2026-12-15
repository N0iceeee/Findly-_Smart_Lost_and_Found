#include <stdio.h>
#include <stdlib.h>
#include <string.h>


struct Item
{
    int id;
    char name[50];
    char category[30];
    char location[50];
    char date[20];
    int returned;

    struct Item *next;
};

struct Item *lostHead = NULL;
struct Item *foundHead = NULL;


void addLostItem()
{
    struct Item *newNode;

    newNode = (struct Item *)malloc(sizeof(struct Item));

    if (newNode == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    printf("\nEnter Item ID: ");
    scanf("%d", &newNode->id);

    printf("Enter Item Name: ");
    scanf(" %49[^\n]", newNode->name);

    printf("Enter Category: ");
    scanf(" %29[^\n]", newNode->category);

    printf("Enter Location: ");
    scanf(" %49[^\n]", newNode->location);

    printf("Enter Date: ");
    scanf(" %19[^\n]", newNode->date);

    newNode->returned = 0;
    newNode->next = NULL;

    if (lostHead == NULL)
    {
        lostHead = newNode;
    }
    else
    {
        struct Item *temp = lostHead;

        while (temp->next != NULL)
        {
            temp = temp->next;
        }

        temp->next = newNode;
    }

    printf("\nLost item reported successfully!\n");
}


void addFoundItem()
{
    struct Item *newNode;
    newNode = (struct Item *)malloc(sizeof(struct Item));

    if (newNode == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    printf("\nEnter Item ID: ");
    scanf("%d", &newNode->id);

    printf("Enter Item Name: ");
    scanf(" %49[^\n]", newNode->name);

    printf("Enter Category: ");
    scanf(" %29[^\n]", newNode->category);

    printf("Enter Location: ");
    scanf(" %49[^\n]", newNode->location);

    printf("Enter Date: ");
    scanf(" %19[^\n]", newNode->date);

    newNode->returned = 0;
    newNode->next = NULL;

    if (foundHead == NULL)
    {
        foundHead = newNode;
    }
    else
    {
        struct Item *temp = foundHead;

        while (temp->next != NULL)
        {
            temp = temp->next;
        }

        temp->next = newNode;
    }

    printf("\nFound item reported successfully!\n");
}


void displayLostItems()
{
    struct Item *temp = lostHead;

    if (temp == NULL)
    {
        printf("\nNo lost items found!\n");
        return;
    }

    printf("\n--- LOST ITEMS ---\n");

    while (temp != NULL)
    {
        printf("\nID: %d", temp->id);
        printf("\nName: %s", temp->name);
        printf("\nCategory: %s", temp->category);
        printf("\nLocation: %s", temp->location);
        printf("\nDate: %s\n", temp->date);

        printf("\nStatus: %s",
       temp->returned == 1 ? "Returned" : "Not Returned");

        temp = temp->next;
    }
}



void displayFoundItems()
{
    struct Item *temp = foundHead;

    if (temp == NULL)
    {
        printf("\nNo found items available!\n");
        return;
    }

    printf("\n--- FOUND ITEMS ---\n");

    while (temp != NULL)
    {
        printf("\nID: %d", temp->id);
        printf("\nName: %s", temp->name);
        printf("\nCategory: %s", temp->category);
        printf("\nLocation: %s", temp->location);
        printf("\nDate: %s\n", temp->date);
        
        printf("\nStatus: %s",
       temp->returned == 1 ? "Returned" : "Not Returned");

        temp = temp->next;
    }
}


void searchItem()
{
    int id, found = 0;
    struct Item *temp;

    printf("\nEnter Item ID to search: ");
    scanf("%d", &id);

    temp = lostHead;

    while (temp != NULL)
    {
        if (temp->id == id)
        {
            printf("\nItem found in LOST list!");
            printf("\nName: %s", temp->name);
            printf("\nLocation: %s\n", temp->location);
            found = 1;
        }

        temp = temp->next;
    }

    temp = foundHead;

    while (temp != NULL)
    {
        if (temp->id == id)
        {
            printf("\nItem found in FOUND list!");
            printf("\nName: %s", temp->name);
            printf("\nLocation: %s\n", temp->location);
            found = 1;
        }

        temp = temp->next;
    }

    if (found == 0)
    {
        printf("\nItem not found!\n");
    }
}



void findMatchingItems()
{
    struct Item *lost = lostHead;
    struct Item *found = foundHead;
    int match = 0;

    while (lost != NULL)
    {
        found = foundHead;

        while (found != NULL)
        {
            if (lost->returned == 0 &&
                strcmp(lost->name, found->name) == 0 &&
                strcmp(lost->category, found->category) == 0)
            {
                printf("\nMATCH FOUND!");
                printf("\nItem Name: %s", lost->name);
                printf("\nCategory: %s", lost->category);
                printf("\nLost Location: %s", lost->location);
                printf("\nFound Location: %s\n", found->location);

                match = 1;
            }

            found = found->next;
        }

        lost = lost->next;
    }

    if (match == 0)
    {
        printf("\nNo matching items found!\n");
    }
}


void markReturned()
{
    int id, found = 0;
    struct Item *temp = lostHead;

    printf("\nEnter Item ID to mark as returned: ");
    scanf("%d", &id);

    while (temp != NULL)
    {
        if (temp->id == id)
        {
            temp->returned = 1;
            printf("\nItem marked as returned successfully!\n");
            found = 1;
            break;
        }

        temp = temp->next;
    }

    if (found == 0)
    {
        printf("\nLost item not found!\n");
    }
}



void saveToFile()
{
    FILE *fp;
    struct Item *temp;

    fp = fopen("lost.txt", "w");
    if (fp == NULL)
    {
        printf("Could not open lost.txt for saving!\n");
        return;
    }

    temp = lostHead;
    while (temp != NULL)
    {
        fprintf(fp, "%d\n%s\n%s\n%s\n%s\n%d\n",
                temp->id, temp->name, temp->category,
                temp->location, temp->date, temp->returned);
        temp = temp->next;
    }
    fclose(fp);

    fp = fopen("found.txt", "w");
    if (fp == NULL)
    {
        printf("Could not open found.txt for saving!\n");
        return;
    }

    temp = foundHead;
    while (temp != NULL)
    {
        fprintf(fp, "%d\n%s\n%s\n%s\n%s\n%d\n",
                temp->id, temp->name, temp->category,
                temp->location, temp->date, temp->returned);
        temp = temp->next;
    }
    fclose(fp);

    printf("\nItems saved successfully!\n");
}


void loadFromFile()
{
    FILE *fp;
    struct Item *newNode, *temp;

    /* Load lost items */
    fp = fopen("lost.txt", "r");
    if (fp != NULL)
    {
        while (1)
        {
            newNode = (struct Item *)malloc(sizeof(struct Item));
            if (newNode == NULL)
            {
                printf("Memory allocation failed while loading lost items!\n");
                break;
            }

            if (fscanf(fp, "%d", &newNode->id) != 1)
            {
                free(newNode);
                break;
            }

            if (fscanf(fp, " %49[^\n]", newNode->name) != 1 ||
                fscanf(fp, " %29[^\n]", newNode->category) != 1 ||
                fscanf(fp, " %49[^\n]", newNode->location) != 1 ||
                fscanf(fp, " %19[^\n]", newNode->date) != 1 ||
                fscanf(fp, "%d", &newNode->returned) != 1)
            {
                printf("A damaged record was found in lost.txt.\n");
                free(newNode);
                break;
            }

            newNode->next = NULL;
            if (lostHead == NULL)
                lostHead = newNode;
            else
            {
                temp = lostHead;
                while (temp->next != NULL)
                    temp = temp->next;
                temp->next = newNode;
            }
        }
        fclose(fp);
    }

    /* Load found items */
    fp = fopen("found.txt", "r");
    if (fp != NULL)
    {
        while (1)
        {
            newNode = (struct Item *)malloc(sizeof(struct Item));
            if (newNode == NULL)
            {
                printf("Memory allocation failed while loading found items!\n");
                break;
            }

            if (fscanf(fp, "%d", &newNode->id) != 1)
            {
                free(newNode);
                break;
            }

            if (fscanf(fp, " %49[^\n]", newNode->name) != 1 ||
                fscanf(fp, " %29[^\n]", newNode->category) != 1 ||
                fscanf(fp, " %49[^\n]", newNode->location) != 1 ||
                fscanf(fp, " %19[^\n]", newNode->date) != 1 ||
                fscanf(fp, "%d", &newNode->returned) != 1)
            {
                printf("A damaged record was found in found.txt.\n");
                free(newNode);
                break;
            }

            newNode->next = NULL;
            if (foundHead == NULL)
                foundHead = newNode;
            else
            {
                temp = foundHead;
                while (temp->next != NULL)
                    temp = temp->next;
                temp->next = newNode;
            }
        }
        fclose(fp);
    }

    printf("\nPrevious records loaded successfully!\n");
}


int main()
{
    int choice;

    loadFromFile();

    do
    {
        printf("\n====================================\n");
        printf("   SMART LOST AND FOUND SYSTEM\n");
        printf("====================================\n");

        printf("1. Report a Lost Item\n");
        printf("2. Report a Found Item\n");
        printf("3. Display Lost Items\n");
        printf("4. Display Found Items\n");
        printf("5. Search for an Item\n");
        printf("6. Find Matching Items\n");
        printf("7. Mark Item as Returned\n");
        printf("8. Exit\n");

        printf("\nEnter your choice: ");
        scanf("%d", &choice);

        switch(choice)
        {
            case 1:
                addLostItem();
                break;

            case 2:
                 addFoundItem();
                break;

            case 3:
                displayLostItems();
                break;

            case 4:
                displayFoundItems();
                break;
            
            case 5:
                searchItem();
                break;

            case 6:
                findMatchingItems();
                break;

            case 7:
                markReturned();
                break;

            case 8:
                saveToFile();
                printf("\nExiting the program. Goodbye!\n");
                break;

            default:
                printf("Invalid choice! Try again.\n");
        }

    } while(choice != 8);

    return 0;
}