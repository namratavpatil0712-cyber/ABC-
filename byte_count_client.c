#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;
    struct sockaddr_in server;

    char data[1000];
    char result[3000];


    sock = socket(AF_INET, SOCK_STREAM, 0);


    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");


    connect(sock, (struct sockaddr*)&server, sizeof(server));


    printf("Enter complete byte stream: ");
    fgets(data, sizeof(data), stdin);

    data[strcspn(data, "\n")] = '\0';


    send(sock, data, strlen(data), 0);


    memset(result, 0, sizeof(result));

    recv(sock, result, sizeof(result) - 1, 0);

    printf("\n%s", result);

    close(sock);

    return 0;
}
