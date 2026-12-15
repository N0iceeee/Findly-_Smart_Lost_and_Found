
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080
#define BUFFER_SIZE 20000

/* Reuse your existing C program without its interactive main */
#define main old_console_main
#include "lost_found.c"
#undef main

/* Decode URL-encoded form data */
void decode(char *src, char *dest, int size)
{
    int i = 0, j = 0;

    while (src[i] && j < size - 1)
    {
        if (src[i] == '+')
        {
            dest[j++] = ' ';
        }
        else if (src[i] == '%' && src[i + 1] && src[i + 2])
        {
            char hex[3] = {src[i + 1], src[i + 2], '\0'};
            dest[j++] = (char)strtol(hex, NULL, 16);
            i += 2;
        }
        else
        {
            dest[j++] = src[i];
        }
        i++;
    }

    dest[j] = '\0';
}

/* Get one field from form data */
void getField(char *body, char *key, char *output, int size)
{
    char data[BUFFER_SIZE];
    char *part;

    output[0] = '\0';
    snprintf(data, sizeof(data), "%s", body);

    part = strtok(data, "&");

    while (part != NULL)
    {
        char *equal = strchr(part, '=');

        if (equal != NULL)
        {
            *equal = '\0';

            if (strcmp(part, key) == 0)
            {
                decode(equal + 1, output, size);
                return;
            }
        }

        part = strtok(NULL, "&");
    }
}

/* Convert text to safe JSON string */
void jsonEscape(char *src, char *dest, int size)
{
    int j = 0;

    for (int i = 0; src[i] && j < size - 2; i++)
    {
        if (src[i] == '"' || src[i] == '\\')
        {
            dest[j++] = '\\';
            dest[j++] = src[i];
        }
        else if (src[i] == '\n')
        {
            dest[j++] = '\\';
            dest[j++] = 'n';
        }
        else if ((unsigned char)src[i] >= 32)
        {
            dest[j++] = src[i];
        }
    }

    dest[j] = '\0';
}

/* Add an item to the correct linked list */
int addWebItem(char *type, char *name, char *category,
               char *location, char *date)
{
    struct Item *newNode;
    struct Item *temp;
    int maxID = 0;

    newNode = malloc(sizeof(struct Item));

    if (newNode == NULL)
        return 0;

    for (temp = lostHead; temp != NULL; temp = temp->next)
        if (temp->id > maxID) maxID = temp->id;

    for (temp = foundHead; temp != NULL; temp = temp->next)
        if (temp->id > maxID) maxID = temp->id;

    newNode->id = maxID + 1;

    snprintf(newNode->name, sizeof(newNode->name), "%s", name);
    snprintf(newNode->category, sizeof(newNode->category), "%s", category);
    snprintf(newNode->location, sizeof(newNode->location), "%s", location);
    snprintf(newNode->date, sizeof(newNode->date), "%s", date);

    newNode->returned = 0;
    newNode->next = NULL;

    if (strcmp(type, "Lost") == 0)
    {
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
    else if (strcmp(type, "Found") == 0)
    {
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
    else
    {
        free(newNode);
        return 0;
    }

    saveToFile();
    return 1;
}

/* Send an HTTP response */
void sendResponse(int client, int status, char *message, char *body)
{
    char response[BUFFER_SIZE];

    int length = snprintf(response, sizeof(response),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: application/json\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Length: %lu\r\n"
        "Connection: close\r\n\r\n%s",
        status, message, (unsigned long)strlen(body), body);

    send(client, response, length, 0);
}

/* Convert linked lists into JSON */
void getAllItems(int client)
{
    char json[BUFFER_SIZE];
    char name[150], category[100], location[150], date[80];
    int used = 0;
    int first = 1;

    used += snprintf(json + used, sizeof(json) - used, "[");

    struct Item *lists[2] = {lostHead, foundHead};

    for (int i = 0; i < 2; i++)
    {
        struct Item *temp = lists[i];

        while (temp != NULL && used < sizeof(json) - 700)
        {
            jsonEscape(temp->name, name, sizeof(name));
            jsonEscape(temp->category, category, sizeof(category));
            jsonEscape(temp->location, location, sizeof(location));
            jsonEscape(temp->date, date, sizeof(date));

            if (!first)
                used += snprintf(json + used, sizeof(json) - used, ",");

            used += snprintf(json + used, sizeof(json) - used,
                "{\"id\":%d,\"name\":\"%s\",\"category\":\"%s\","
                "\"location\":\"%s\",\"date\":\"%s\","
                "\"type\":\"%s\",\"returned\":%s}",
                temp->id, name, category, location, date,
                i == 0 ? "Lost" : "Found",
                temp->returned ? "true" : "false");

            first = 0;
            temp = temp->next;
        }
    }

    snprintf(json + used, sizeof(json) - used, "]");
    sendResponse(client, 200, "OK", json);
}

/* Mark a lost item as returned */
void returnWebItem(int client, char *body)
{
    char idText[30];
    int id;

    getField(body, "id", idText, sizeof(idText));
    id = atoi(idText);

    struct Item *temp = lostHead;

    while (temp != NULL)
    {
        if (temp->id == id)
        {
            temp->returned = 1;
            saveToFile();
            sendResponse(client, 200, "OK",
                "{\"success\":true}");
            return;
        }

        temp = temp->next;
    }

    sendResponse(client, 404, "Not Found",
        "{\"success\":false,\"message\":\"Item not found\"}");
}

/* Handle incoming browser requests */
void handleRequest(int client, char *request)
{
    char method[20], path[100];
    char *headerEnd = strstr(request, "\r\n\r\n");
    char *body = headerEnd ? headerEnd + 4 : "";

    sscanf(request, "%19s %99s", method, path);

    if (strcmp(method, "OPTIONS") == 0)
    {
        sendResponse(client, 200, "OK", "{}");
    }
    else if (strcmp(method, "GET") == 0 &&
             strcmp(path, "/api/items") == 0)
    {
        getAllItems(client);
    }
    else if (strcmp(method, "POST") == 0 &&
             strcmp(path, "/api/items") == 0)
    {
        char type[20], name[100], category[60];
        char location[100], date[30];

        getField(body, "type", type, sizeof(type));
        getField(body, "name", name, sizeof(name));
        getField(body, "category", category, sizeof(category));
        getField(body, "location", location, sizeof(location));
        getField(body, "date", date, sizeof(date));

        if (name[0] == '\0' || category[0] == '\0' ||
            location[0] == '\0' || date[0] == '\0')
        {
            sendResponse(client, 400, "Bad Request",
                "{\"success\":false,\"message\":\"Missing details\"}");
        }
        else if (addWebItem(type, name, category, location, date))
        {
            sendResponse(client, 201, "Created",
                "{\"success\":true}");
        }
        else
        {
            sendResponse(client, 400, "Bad Request",
                "{\"success\":false}");
        }
    }
    else if (strcmp(method, "POST") == 0 &&
             strcmp(path, "/api/return") == 0)
    {
        returnWebItem(client, body);
    }
    else
    {
        sendResponse(client, 404, "Not Found",
            "{\"message\":\"Route not found\"}");
    }
}

int main()
{
    int server, client;
    struct sockaddr_in address;
    int option = 1;

    loadFromFile();

    server = socket(AF_INET, SOCK_STREAM, 0);

    if (server < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               &option, sizeof(option));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server, (struct sockaddr *)&address,
             sizeof(address)) < 0)
    {
        perror("Port binding failed");
        close(server);
        return 1;
    }

    if (listen(server, 10) < 0)
    {
        perror("Listen failed");
        close(server);
        return 1;
    }

    printf("\nFindly C Server is running!\n");
    printf("Open your website using Live Server.\n");
    printf("API address: http://localhost:8080\n");
    printf("Press Ctrl + C to stop the server.\n");

    while (1)
    {
        char request[BUFFER_SIZE];
        int received = 0;
        int contentLength = 0;
        char *headerEnd;

        client = accept(server, NULL, NULL);

        if (client < 0)
            continue;

        memset(request, 0, sizeof(request));

        while (received < BUFFER_SIZE - 1)
        {
            int n = recv(client, request + received,
                         BUFFER_SIZE - 1 - received, 0);

            if (n <= 0)
                break;

            received += n;
            request[received] = '\0';

            headerEnd = strstr(request, "\r\n\r\n");

            if (headerEnd != NULL)
            {
                char *lengthHeader = strstr(request, "Content-Length:");

                if (lengthHeader != NULL)
                    contentLength = atoi(lengthHeader + 15);

                int headerSize = (int)(headerEnd + 4 - request);

                if (received >= headerSize + contentLength)
                    break;
            }
        }

        if (received > 0)
            handleRequest(client, request);

        close(client);
    }

    close(server);
    return 0;
}
