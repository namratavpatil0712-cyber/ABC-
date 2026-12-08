// server


#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/socket.h> 
#include<netinet/in.h>

int main()
{
    int serversocket, clientsocket;
    struct sockaddr_in serveraddr, clientaddr;       //adress
    socklen_t addr_size;                                //size 

    int num1, num2, result;
    char op;

    // Create socket
    serversocket = socket(AF_INET, SOCK_STREAM, 0);

    serveraddr.sin_family = AF_INET;
    serveraddr.sin_port = htons(9000);
    serveraddr.sin_addr.s_addr = INADDR_ANY;

    // Bind
    bind(serversocket, (struct sockaddr *)&serveraddr, sizeof(serveraddr));

    // Listen
    listen(serversocket, 5);
    printf("Server is waiting for client...\n");

    addr_size = sizeof(clientaddr);        

    // Accept
    clientsocket = accept(serversocket, (struct sockaddr *)&clientaddr, &addr_size);

    printf("Client Connected\n");

    // Receive data
    recv(clientsocket, &num1, sizeof(num1), 0);
    recv(clientsocket, &op, sizeof(op), 0);
    recv(clientsocket, &num2, sizeof(num2), 0);

    // Perform calculation
    switch(op)
    {
        case '+':
            result = num1 + num2;
            break;

        case '-':
            result = num1 - num2;
            break;

        case '*':
            result = num1 * num2;
            break;

        case '/':
            result = num1 / num2;
            break;

        default:
            result = 0;
    }

    // Send result
    send(clientsocket, &result, sizeof(result), 0);

    printf("Result Sent Successfully\n");

    close(clientsocket);
    close(serversocket);

    return 0;
}
