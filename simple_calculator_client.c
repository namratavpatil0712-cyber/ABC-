#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<arpa/inet.h>

int main()
{
    int clientsocket;
    struct sockaddr_in serveraddr;

    int num1, num2, result;
    char op;

    // Create socket
    clientsocket = socket(AF_INET, SOCK_STREAM, 0);

    serveraddr.sin_family = AF_INET;
    serveraddr.sin_port = htons(9000);
    serveraddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect
    connect(clientsocket, (struct sockaddr *)&serveraddr, sizeof(serveraddr));

    // Input
    printf("Enter First Number : ");
    scanf("%d", &num1);

    printf("Enter Operator (+,-,*,/) : ");
    scanf(" %c", &op);

    printf("Enter Second Number : ");
    scanf("%d", &num2);

    // Send data
    send(clientsocket, &num1, sizeof(num1), 0);
    send(clientsocket, &op, sizeof(op), 0);
    send(clientsocket, &num2, sizeof(num2), 0);

    // Receive result
    recv(clientsocket, &result, sizeof(result), 0);

    printf("\nResult = %d\n", result);

    close(clientsocket);

    return 0;
}
