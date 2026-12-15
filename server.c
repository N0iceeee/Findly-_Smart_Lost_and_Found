
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <curl/curl.h>
#include <cjson/cJSON.h>

#define BUFFER_SIZE 20000

#define main old_console_main
#include "lost_found.c"
#undef main

char *SUPABASE_URL;
char *SUPABASE_KEY;

struct Memory {
    char *data;
    size_t size;
};

size_t writeCallback(void *contents, size_t size,
                     size_t nmemb, void *userp)
{
    size_t total = size * nmemb;
    struct Memory *memory = userp;

    char *newData = realloc(memory->data,
                            memory->size + total + 1);

    if (newData == NULL)
        return 0;

    memory->data = newData;
    memcpy(memory->data + memory->size, contents, total);
    memory->size += total;
    memory->data[memory->size] = '\0';

    return total;
}

int supabaseRequest(char *method, char *url,
                    char *payload, struct Memory *response)
{
    CURL *curl = curl_easy_init();
    struct curl_slist *headers = NULL;
    CURLcode result;
    long status = 0;

    if (curl == NULL)
        return 0;

    response->data = malloc(1);
    response->size = 0;

    if (response->data == NULL) {
        curl_easy_cleanup(curl);
        return 0;
    }

    response->data[0] = '\0';

    headers = curl_slist_append(
        headers, "Content-Type: application/json");

    char apiHeader[500];
    char authHeader[550];

    snprintf(apiHeader, sizeof(apiHeader),
             "apikey: %s", SUPABASE_KEY);

    snprintf(authHeader, sizeof(authHeader),
             "Authorization: Bearer %s", SUPABASE_KEY);

    headers = curl_slist_append(headers, apiHeader);
    headers = curl_slist_append(headers, authHeader);

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);

    if (strcmp(method, "POST") == 0) {
        headers = curl_slist_append(
            headers, "Prefer: return=minimal");

        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload);
    }
    else if (strcmp(method, "PATCH") == 0) {
        headers = curl_slist_append(
            headers, "Prefer: return=minimal");

        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PATCH");
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload);
    }

    result = curl_easy_perform(curl);

    if (result == CURLE_OK)
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    else
        fprintf(stderr, "Supabase connection error: %s\n",
                curl_easy_strerror(result));

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK || status < 200 || status >= 300) {
        fprintf(stderr, "Supabase HTTP status: %ld\n", status);

        if (response->data && response->data[0])
            fprintf(stderr, "Supabase response: %s\n",
                    response->data);

        free(response->data);
        response->data = NULL;
        return 0;
    }

    return 1;
}

/* Add a loaded item to the correct linked list */
void appendItem(int id, char *name, char *category,
                char *location, char *date,
                char *type, int returned)
{
    struct Item *node = malloc(sizeof(struct Item));
    struct Item *temp;

    if (node == NULL)
        return;

    node->id = id;
    snprintf(node->name, sizeof(node->name), "%s", name);
    snprintf(node->category, sizeof(node->category), "%s", category);
    snprintf(node->location, sizeof(node->location), "%s", location);
    snprintf(node->date, sizeof(node->date), "%s", date);
    node->returned = returned;
    node->next = NULL;

    struct Item **head;

    if (strcmp(type, "Lost") == 0)
        head = &lostHead;
    else
        head = &foundHead;

    if (*head == NULL) {
        *head = node;
    }
    else {
        temp = *head;

        while (temp->next != NULL)
            temp = temp->next;

        temp->next = node;
    }
}

/* Load all items from Supabase into linked lists */
int loadFromSupabase(void)
{
    char url[1000];

    snprintf(url, sizeof(url),
             "%s/rest/v1/items?select=*&order=id.asc",
             SUPABASE_URL);

    struct Memory response;

    printf("Loading records from Supabase...\n");

    if (!supabaseRequest("GET", url, NULL, &response))
        return 0;

    cJSON *root = cJSON_Parse(response.data);

    if (!cJSON_IsArray(root)) {
        printf("Could not read Supabase records.\n");
        cJSON_Delete(root);
        free(response.data);
        return 0;
    }

    int count = 0;
    cJSON *item;

    cJSON_ArrayForEach(item, root) {
        cJSON *id = cJSON_GetObjectItemCaseSensitive(item, "id");
        cJSON *name = cJSON_GetObjectItemCaseSensitive(item, "name");
        cJSON *category = cJSON_GetObjectItemCaseSensitive(item, "category");
        cJSON *location = cJSON_GetObjectItemCaseSensitive(item, "location");
        cJSON *date = cJSON_GetObjectItemCaseSensitive(item, "date");
        cJSON *type = cJSON_GetObjectItemCaseSensitive(item, "type");
        cJSON *returned = cJSON_GetObjectItemCaseSensitive(item, "returned");

        if (cJSON_IsNumber(id) &&
            cJSON_IsString(name) &&
            cJSON_IsString(category) &&
            cJSON_IsString(location) &&
            cJSON_IsString(date) &&
            cJSON_IsString(type) &&
            (strcmp(type->valuestring, "Lost") == 0 ||
             strcmp(type->valuestring, "Found") == 0)) {

            appendItem(
                id->valueint,
                name->valuestring,
                category->valuestring,
                location->valuestring,
                date->valuestring,
                type->valuestring,
                cJSON_IsTrue(returned)
            );

            count++;
        }
    }

    cJSON_Delete(root);
    free(response.data);

    printf("%d records loaded from Supabase!\n", count);

    return 1;
}

/* Find the next available ID */
int getNextID(void)
{
    int maxID = 0;
    struct Item *temp;

    for (temp = lostHead; temp != NULL; temp = temp->next)
        if (temp->id > maxID)
            maxID = temp->id;

    for (temp = foundHead; temp != NULL; temp = temp->next)
        if (temp->id > maxID)
            maxID = temp->id;

    return maxID + 1;
}

/* Save a new item to Supabase and then to linked list */
int addWebItem(char *type, char *name, char *category,
               char *location, char *date)
{
    int id = getNextID();

    cJSON *item = cJSON_CreateObject();

    cJSON_AddNumberToObject(item, "id", id);
    cJSON_AddStringToObject(item, "name", name);
    cJSON_AddStringToObject(item, "category", category);
    cJSON_AddStringToObject(item, "location", location);
    cJSON_AddStringToObject(item, "date", date);
    cJSON_AddStringToObject(item, "type", type);
    cJSON_AddBoolToObject(item, "returned", 0);

    char *payload = cJSON_PrintUnformatted(item);

    char url[1000];

    snprintf(url, sizeof(url), "%s/rest/v1/items",
             SUPABASE_URL);

    struct Memory response;

    int success = supabaseRequest("POST", url, payload, &response);

    free(payload);
    cJSON_Delete(item);

    if (!success)
        return 0;

    free(response.data);

    appendItem(id, name, category, location, date, type, 0);

    printf("Item %d saved to Supabase!\n", id);

    return 1;
}

/* Update an item as returned in Supabase */
int updateReturnedInSupabase(int id)
{
    char url[1000];
    char payload[] = "{\"returned\":true}";

    snprintf(url, sizeof(url),
             "%s/rest/v1/items?id=eq.%d",
             SUPABASE_URL, id);

    struct Memory response;

    int success = supabaseRequest(
        "PATCH", url, payload, &response);

    free(response.data);

    return success;
}

/* Decode URL-encoded form data */
void decode(char *src, char *dest, int size)
{
    int i = 0, j = 0;

    while (src[i] && j < size - 1) {
        if (src[i] == '+') {
            dest[j++] = ' ';
        }
        else if (src[i] == '%' && src[i + 1] && src[i + 2]) {
            char hex[3] = {src[i + 1], src[i + 2], '\0'};
            dest[j++] = (char)strtol(hex, NULL, 16);
            i += 2;
        }
        else {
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

    while (part != NULL) {
        char *equal = strchr(part, '=');

        if (equal != NULL) {
            *equal = '\0';

            if (strcmp(part, key) == 0) {
                decode(equal + 1, output, size);
                return;
            }
        }

        part = strtok(NULL, "&");
    }
}

/* Send an HTTP response */
void sendResponse(int client, int status,
                  char *message, char *body)
{
    char response[BUFFER_SIZE + 500];

    int length = snprintf(
        response, sizeof(response),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: application/json\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Length: %lu\r\n"
        "Connection: close\r\n\r\n%s",
        status, message,
        (unsigned long)strlen(body), body
    );

    int sent = 0;

    while (sent < length) {
        int n = send(client, response + sent,
                     length - sent, 0);

        if (n <= 0)
            break;

        sent += n;
    }
}

/* Convert linked lists into JSON */
void getAllItems(int client)
{
    cJSON *root = cJSON_CreateArray();

    struct Item *lists[2] = {lostHead, foundHead};

    for (int i = 0; i < 2; i++) {
        struct Item *temp = lists[i];

        while (temp != NULL) {
            cJSON *item = cJSON_CreateObject();

            cJSON_AddNumberToObject(item, "id", temp->id);
            cJSON_AddStringToObject(item, "name", temp->name);
            cJSON_AddStringToObject(item, "category", temp->category);
            cJSON_AddStringToObject(item, "location", temp->location);
            cJSON_AddStringToObject(item, "date", temp->date);
            cJSON_AddStringToObject(
                item, "type", i == 0 ? "Lost" : "Found");
            cJSON_AddBoolToObject(item, "returned", temp->returned);

            cJSON_AddItemToArray(root, item);

            temp = temp->next;
        }
    }

    char *json = cJSON_PrintUnformatted(root);

    sendResponse(client, 200, "OK", json);

    free(json);
    cJSON_Delete(root);
}

/* Mark a lost item as returned */
void returnWebItem(int client, char *body)
{
    char idText[30];
    int id;

    getField(body, "id", idText, sizeof(idText));
    id = atoi(idText);

    struct Item *temp = lostHead;

    while (temp != NULL) {
        if (temp->id == id) {

            if (!updateReturnedInSupabase(id)) {
                sendResponse(client, 500, "Internal Server Error",
                    "{\"success\":false,\"message\":\"Database update failed\"}");
                return;
            }

            temp->returned = 1;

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

    if (strcmp(method, "OPTIONS") == 0) {
        sendResponse(client, 200, "OK", "{}");
    }
    else if (strcmp(method, "GET") == 0 &&
             strcmp(path, "/api/items") == 0) {
        getAllItems(client);
    }
    else if (strcmp(method, "POST") == 0 &&
             strcmp(path, "/api/items") == 0) {

        char type[20], name[100], category[60];
        char location[100], date[30];

        getField(body, "type", type, sizeof(type));
        getField(body, "name", name, sizeof(name));
        getField(body, "category", category, sizeof(category));
        getField(body, "location", location, sizeof(location));
        getField(body, "date", date, sizeof(date));

        if (name[0] == '\0' || category[0] == '\0' ||
            location[0] == '\0' || date[0] == '\0' ||
            (strcmp(type, "Lost") != 0 &&
             strcmp(type, "Found") != 0)) {

            sendResponse(client, 400, "Bad Request",
                "{\"success\":false,\"message\":\"Invalid or missing details\"}");
        }
        else if (addWebItem(type, name, category,
                            location, date)) {

            sendResponse(client, 201, "Created",
                "{\"success\":true}");
        }
        else {
            sendResponse(client, 500, "Internal Server Error",
                "{\"success\":false,\"message\":\"Could not save item to database\"}");
        }
    }
    else if (strcmp(method, "POST") == 0 &&
             strcmp(path, "/api/return") == 0) {
        returnWebItem(client, body);
    }
    else {
        sendResponse(client, 404, "Not Found",
            "{\"message\":\"Route not found\"}");
    }
}

int main(void)
{
    int server, client;
    struct sockaddr_in address;
    int option = 1;

    int port = 8080;
    char *render_port = getenv("PORT");

    if (render_port != NULL) {
        port = atoi(render_port);
    }

    SUPABASE_URL = getenv("SUPABASE_URL");
    SUPABASE_KEY = getenv("SUPABASE_KEY");

    if (SUPABASE_URL == NULL || SUPABASE_KEY == NULL ||
        strlen(SUPABASE_URL) == 0 ||
        strlen(SUPABASE_KEY) == 0) {
        printf("Supabase credentials are missing!\n");
        return 1;
    }

    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
        printf("Could not initialize libcurl!\n");
        return 1;
    }

    if (!loadFromSupabase()) {
        printf("Could not load data from Supabase. Server not started.\n");
        curl_global_cleanup();
        return 1;
    }

    server = socket(AF_INET, SOCK_STREAM, 0);

    if (server < 0) {
        perror("Socket creation failed");
        curl_global_cleanup();
        return 1;
    }

    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               &option, sizeof(option));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server, (struct sockaddr *)&address,
             sizeof(address)) < 0) {
        perror("Port binding failed");
        close(server);
        curl_global_cleanup();
        return 1;
    }

    if (listen(server, 10) < 0) {
        perror("Listen failed");
        close(server);
        curl_global_cleanup();
        return 1;
    }

    printf("\nFindly C Server is running!\n");
    printf("Connected to Supabase successfully!\n");
    printf("Server listening on port %d\n", port);
    printf("Press Ctrl + C to stop the server.\n");

    while (1) {
        char request[BUFFER_SIZE];
        int received = 0;
        int contentLength = 0;
        char *headerEnd;

        client = accept(server, NULL, NULL);

        if (client < 0)
            continue;

        memset(request, 0, sizeof(request));

        while (received < BUFFER_SIZE - 1) {
            int n = recv(client, request + received,
                         BUFFER_SIZE - 1 - received, 0);

            if (n <= 0)
                break;

            received += n;
            request[received] = '\0';

            headerEnd = strstr(request, "\r\n\r\n");

            if (headerEnd != NULL) {
                char *lengthHeader =
                    strstr(request, "Content-Length:");

                if (lengthHeader != NULL)
                    contentLength = atoi(lengthHeader + 15);

                int headerSize =
                    (int)(headerEnd + 4 - request);

                if (received >= headerSize + contentLength)
                    break;
            }
        }

        if (received > 0)
            handleRequest(client, request);

        close(client);
    }

    close(server);
    curl_global_cleanup();

    return 0;
}
