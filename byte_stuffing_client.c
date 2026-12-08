#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;

    char data[200];
    char result[400];

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8081);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr *)&server, sizeof(server));

    printf("Enter data: ");
    scanf("%s", data);

    /* Send complete data at once */
    send(sock, data, strlen(data) + 1, 0);

    /* Receive complete stuffed frame */
    recv(sock, result, sizeof(result), 0);

    printf("Stuffed Frame: %s\n", result);

    close(sock);

    return 0;
}
