
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <arpa/inet.h>

#define PORT 8080
#define RESULT_SIZE 12000
#define SEARCH_SIZE 1000

int sendAll(int sock, const void *data, int size)
{
    int sent = 0;

    while (sent < size)
    {
        int n = send(sock, (char *)data + sent, size - sent, 0);

        if (n <= 0)
            return -1;

        sent += n;
    }

    return 0;
}

int recvAll(int sock, void *data, int size)
{
    int received = 0;

    while (received < size)
    {
        int n = recv(sock, (char *)data + received, size - received, 0);

        if (n <= 0)
            return -1;

        received += n;
    }

    return 0;
}

int main()
{
    int sock;
    struct sockaddr_in server;

    char ip[50] = {0};
    char searchIP[50] = {0};
    char result[RESULT_SIZE] = {0};
    char searchResult[SEARCH_SIZE] = {0};

    int subnets;
    uint32_t networkSubnets;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Connection failed");
        close(sock);
        exit(1);
    }

    printf("SUBNETTING CLIENT\n");
    printf("Connected to server.\n\n");

    printf("Enter IP address in CIDR format: ");
    scanf("%49s", ip);

    printf("Enter number of subnets: ");
    scanf("%d", &subnets);

    if (subnets <= 0)
    {
        printf("Invalid number of subnets.\n");
        close(sock);
        return 1;
    }

    networkSubnets = htonl((uint32_t)subnets);

    if (sendAll(sock, ip, sizeof(ip)) < 0 ||
        sendAll(sock, &networkSubnets, sizeof(networkSubnets)) < 0)
    {
        printf("Data sending failed.\n");
        close(sock);
        return 1;
    }

    printf("\nData sent to server.\n");

    if (recvAll(sock, result, sizeof(result)) < 0)
    {
        printf("Result reception failed.\n");
        close(sock);
        return 1;
    }

    printf("\n%s\n", result);

    if (strstr(result, "SUBNETTING RESULT") == NULL)
    {
        close(sock);
        return 0;
    }

    printf("Enter IP address to find its subnet: ");
    scanf("%49s", searchIP);

    if (sendAll(sock, searchIP, sizeof(searchIP)) < 0)
    {
        printf("Search IP sending failed.\n");
        close(sock);
        return 1;
    }

    if (recvAll(sock, searchResult, sizeof(searchResult)) < 0)
    {
        printf("Search result reception failed.\n");
        close(sock);
        return 1;
    }

    printf("\n%s\n", searchResult);

    close(sock);

    return 0;
}
