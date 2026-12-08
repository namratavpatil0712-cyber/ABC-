
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main()
{
    int clientsocket;
    char serverresponse[256];

    struct sockaddr_in serveraddress;

    clientsocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientsocket < 0)
    {
        printf("Socket is not created\n");
        return 1;
    }

    printf("Socket created successfully\n");

    memset(&serveraddress, 0, sizeof(serveraddress));

    serveraddress.sin_family = AF_INET;
    serveraddress.sin_port = htons(8080);

    inet_pton(AF_INET, "127.0.0.1", &serveraddress.sin_addr);

    if (connect(clientsocket, (struct sockaddr *)&serveraddress, sizeof(serveraddress)) < 0)
    {
        printf("Connection failed\n");
        close(clientsocket);
        return 1;
    }

    printf("Connection established\n");

    recv(clientsocket, serverresponse, sizeof(serverresponse), 0);

    printf("The reply from the server is: %s\n", serverresponse);

    close(clientsocket);

    return 0;
}
