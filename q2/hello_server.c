
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int serverSock, clientSock;
    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    char message[100];

    serverSock = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Bind failed");
        return 1;
    }

    listen(serverSock, 1);

    printf("Server waiting for client...\n");

    clientSock = accept(serverSock, (struct sockaddr *)&client, &len);

    if (clientSock < 0)
    {
        perror("Accept failed");
        return 1;
    }

    printf("Client connected.\n");

    recv(clientSock, message, sizeof(message), 0);
    printf("Client: %s\n", message);

    strcpy(message, "Hello Client!");
    send(clientSock, message, strlen(message) + 1, 0);

    printf("Server: %s\n", message);

    close(clientSock);
    close(serverSock);

    return 0;
}
