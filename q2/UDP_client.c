#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>

int main()
{
    // Create Socket
    int clientsocket;
    char serverresponse[256];
    char clientmessage[256] = "Hello Server";

    struct sockaddr_in serveraddress;
    socklen_t len;

    clientsocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientsocket < 0)
        printf("Socket is not created\n");
    else
        printf("Socket is created successfully\n");

    serveraddress.sin_family = AF_INET;
    serveraddress.sin_port = htons(9000);
    serveraddress.sin_addr.s_addr = INADDR_ANY;

    len = sizeof(serveraddress);

    // Send message to server
    sendto(clientsocket, clientmessage, strlen(clientmessage) + 1, 0,
           (struct sockaddr *)&serveraddress, len);

    // Receive reply from server
    recvfrom(clientsocket, serverresponse, sizeof(serverresponse), 0,
             (struct sockaddr *)&serveraddress, &len);

    printf("The reply from the server is : %s\n", serverresponse);

    close(clientsocket);

    return 0;
}
