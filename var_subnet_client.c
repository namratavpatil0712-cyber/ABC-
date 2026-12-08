
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_SUBNETS 20

int sendAll(int sock, void *buffer, size_t size)
{
    size_t total = 0;

    while (total < size)
    {
        ssize_t n = send(sock, (char *)buffer + total, size - total, 0);

        if (n <= 0)
            return 0;

        total += n;
    }

    return 1;
}

int main()
{
    int sock;
    struct sockaddr_in server;

    char ip[50] = {0};
    int subnets;

    uint32_t required[MAX_SUBNETS] = {0};
    uint32_t requiredNet[MAX_SUBNETS] = {0};

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("Enter IP Address: ");
    scanf("%49s", ip);

    printf("Enter number of subnets: ");
    scanf("%d", &subnets);

    if (subnets < 1 || subnets > MAX_SUBNETS)
    {
        printf("Invalid number of subnets\n");
        close(sock);
        return 1;
    }

    for (int i = 0; i < subnets; i++)
    {
        printf("Enter required IPs for subnet %d: ", i + 1);
        scanf("%u", &required[i]);

        if (required[i] == 0)
        {
            printf("Required IPs must be greater than zero\n");
            close(sock);
            return 1;
        }

        requiredNet[i] = htonl(required[i]);
    }

    uint32_t countNet = htonl((uint32_t)subnets);

    if (!sendAll(sock, ip, sizeof(ip)) ||
        !sendAll(sock, &countNet, sizeof(countNet)) ||
        !sendAll(sock, requiredNet, sizeof(requiredNet)))
    {
        printf("Sending data failed\n");
        close(sock);
        return 1;
    }

    printf("\nData sent successfully to server.\n");

    close(sock);

    return 0;
}
