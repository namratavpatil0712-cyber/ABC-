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
    int serversocket, bindstatus;
    char servermessage[256] = "Hello Client and we are connected now";
    char clientmessage[256];

    struct sockaddr_in serveraddress, clientaddress;
    socklen_t clientsize;

    // Create UDP Socket
    serversocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serversocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

    serveraddress.sin_family = AF_INET;
    serveraddress.sin_port = htons(9000);
    serveraddress.sin_addr.s_addr = INADDR_ANY;

    // Bind Socket
    bindstatus = bind(serversocket, (struct sockaddr *)&serveraddress, sizeof(serveraddress));

    if (bindstatus < 0)
    {
        printf("Binding failed\n");
        close(serversocket);
        return 1;
    }

    printf("Binding is successful\n");
    printf("Waiting for client message...\n");

    clientsize = sizeof(clientaddress);

    // Receive message from client
    recvfrom(serversocket, clientmessage, sizeof(clientmessage), 0,
             (struct sockaddr *)&clientaddress, &clientsize);

    printf("Message received from client : %s\n", clientmessage);

    // Send reply to client
    sendto(serversocket, servermessage, strlen(servermessage) + 1, 0,
           (struct sockaddr *)&clientaddress, clientsize);

    printf("Reply sent to client\n");

    close(serversocket);

    return 0;
}
