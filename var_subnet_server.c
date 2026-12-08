
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_SUBNETS 20

int recvAll(int sock, void *buffer, size_t size)
{
    size_t total = 0;
    while (total < size)
    {
        ssize_t n = recv(sock, (char *)buffer + total, size - total, 0);
        if (n <= 0)
            return 0;
        total += n;
    }
    return 1;
}

void numberToIP(uint32_t ip, char *result)
{
    sprintf(result, "%u.%u.%u.%u",
            (ip >> 24) & 255,
            (ip >> 16) & 255,
            (ip >> 8) & 255,
            ip & 255);
}

int main()
{
    int serverSock, clientSock;
    struct sockaddr_in server, client;
    socklen_t clientLen = sizeof(client);

    char ip[50] = {0};
    char className[10];

    uint32_t countNet;
    uint32_t requiredNet[MAX_SUBNETS] = {0};
    uint32_t required[MAX_SUBNETS] = {0};

    uint64_t subnetSizes[MAX_SUBNETS];

    serverSock = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(serverSock);
        return 1;
    }

    if (listen(serverSock, 5) < 0)
    {
        perror("Listen failed");
        close(serverSock);
        return 1;
    }

    printf("Server waiting for client...\n");

    clientSock = accept(serverSock, (struct sockaddr *)&client, &clientLen);

    if (clientSock < 0)
    {
        perror("Accept failed");
        close(serverSock);
        return 1;
    }

    if (!recvAll(clientSock, ip, sizeof(ip)) ||
        !recvAll(clientSock, &countNet, sizeof(countNet)) ||
        !recvAll(clientSock, requiredNet, sizeof(requiredNet)))
    {
        printf("Receiving data failed\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    uint32_t count = ntohl(countNet);

    if (count < 1 || count > MAX_SUBNETS)
    {
        printf("Invalid number of subnets\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    for (int i = 0; i < count; i++)
    {
        required[i] = ntohl(requiredNet[i]);

        if (required[i] == 0)
        {
            printf("Invalid host requirement\n");
            close(clientSock);
            close(serverSock);
            return 1;
        }
    }

    int a, b, c, d;
    char extra;

    if (sscanf(ip, "%d.%d.%d.%d%c", &a, &b, &c, &d, &extra) != 4 ||
        a < 0 || a > 255 ||
        b < 0 || b > 255 ||
        c < 0 || c > 255 ||
        d < 0 || d > 255)
    {
        printf("Invalid IP address\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    int defaultPrefix;

    if (a >= 1 && a <= 126)
    {
        strcpy(className, "A");
        defaultPrefix = 8;
    }
    else if (a >= 128 && a <= 191)
    {
        strcpy(className, "B");
        defaultPrefix = 16;
    }
    else if (a >= 192 && a <= 223)
    {
        strcpy(className, "C");
        defaultPrefix = 24;
    }
    else
    {
        printf("Class D and E addresses are not supported\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    for (int i = 0; i < count - 1; i++)
    {
        for (int j = i + 1; j < count; j++)
        {
            if (required[i] < required[j])
            {
                uint32_t temp = required[i];
                required[i] = required[j];
                required[j] = temp;
            }
        }
    }

    uint32_t inputIP = ((uint32_t)a << 24) |
                       ((uint32_t)b << 16) |
                       ((uint32_t)c << 8) |
                       (uint32_t)d;

    uint32_t originalMask = 0xFFFFFFFFu << (32 - defaultPrefix);
    uint32_t baseNetwork = inputIP & originalMask;

    uint64_t networkEnd = (uint64_t)baseNetwork +
                          (1ULL << (32 - defaultPrefix));

    for (int i = 0; i < count; i++)
    {
        uint64_t needed = (uint64_t)required[i] + 2;
        uint64_t size = 1;

        while (size < needed)
            size *= 2;

        subnetSizes[i] = size;

        if (size > (1ULL << (32 - defaultPrefix)))
        {
            printf("Required hosts exceed available network capacity\n");
            close(clientSock);
            close(serverSock);
            return 1;
        }
    }

    uint64_t current = (uint64_t)inputIP &
                       ~(subnetSizes[0] - 1);

    if (current < baseNetwork)
        current = baseNetwork;

    printf("\nVLSM SUBNETTING\n\n");
    printf("IP Address: %s\n", ip);
    printf("Class: %s\n", className);
    printf("Number of Subnets: %u\n\n", count);

    printf("+---------+--------------+-----------------+-----------------+-------------------+--------+\n");
    printf("| Subnet  | Required IPs | Subnet ID       | Broadcast ID    | Subnet Mask       | Prefix |\n");
    printf("+---------+--------------+-----------------+-----------------+-------------------+--------+\n");

    for (int i = 0; i < count; i++)
    {
        uint64_t size = subnetSizes[i];

        current = (current + size - 1) & ~(size - 1);

        if (current < baseNetwork || current + size > networkEnd)
        {
            printf("Not enough address space for all subnets\n");
            close(clientSock);
            close(serverSock);
            return 1;
        }

        uint32_t subnetID = (uint32_t)current;
        uint32_t broadcast = (uint32_t)(current + size - 1);

        int hostBits = 0;
        uint64_t temp = size;

        while (temp > 1)
        {
            hostBits++;
            temp >>= 1;
        }

        int prefix = 32 - hostBits;
        uint32_t mask = 0xFFFFFFFFu << hostBits;

        char subnetText[20], broadcastText[20];

        numberToIP(subnetID, subnetText);
        numberToIP(broadcast, broadcastText);

        printf("| %-7d | %-12u | %-15s | %-15s | %3u.%3u.%3u.%3u | /%-5d |\n",
               i + 1,
               required[i],
               subnetText,
               broadcastText,
               (mask >> 24) & 255,
               (mask >> 16) & 255,
               (mask >> 8) & 255,
               mask & 255,
               prefix);

        printf("+---------+--------------+-----------------+-----------------+-------------------+--------+\n");

        current += size;
    }

    close(clientSock);
    close(serverSock);

    return 0;
}
