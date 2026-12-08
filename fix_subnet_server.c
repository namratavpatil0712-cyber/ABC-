
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <arpa/inet.h>

#define PORT 8080
#define RESULT_SIZE 12000
#define SEARCH_SIZE 1000
#define MAX_SUBNETS 128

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

int validIP(int a, int b, int c, int d)
{
    return a >= 0 && a <= 255 &&
           b >= 0 && b <= 255 &&
           c >= 0 && c <= 255 &&
           d >= 0 && d <= 255;
}

uint32_t ipToNumber(int a, int b, int c, int d)
{
    return ((uint32_t)a << 24) |
           ((uint32_t)b << 16) |
           ((uint32_t)c << 8) |
           (uint32_t)d;
}

void numberToIP(uint32_t ip, char *str)
{
    sprintf(str, "%u.%u.%u.%u",
            (ip >> 24) & 255,
            (ip >> 16) & 255,
            (ip >> 8) & 255,
            ip & 255);
}

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server, client;
    socklen_t addrlen = sizeof(client);

    char ip[50] = {0};
    char searchIP[50] = {0};
    char result[RESULT_SIZE] = {0};
    char searchResult[SEARCH_SIZE] = {0};

    uint32_t subnets;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        exit(1);
    }

    if (listen(server_fd, 5) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        exit(1);
    }

    printf("SUBNETTING SERVER\n");
    printf("Waiting for client...\n");

    client_fd = accept(server_fd, (struct sockaddr *)&client, &addrlen);

    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        exit(1);
    }

    printf("Client connected.\n");

    if (recvAll(client_fd, ip, sizeof(ip)) < 0 ||
        recvAll(client_fd, &subnets, sizeof(subnets)) < 0)
    {
        printf("Data reception failed.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    subnets = ntohl(subnets);

    printf("IP received: %s\n", ip);
    printf("Number of subnets: %u\n", subnets);

    int a, b, c, d, prefix;
    char extra;

    if (sscanf(ip, "%d.%d.%d.%d/%d%c",
               &a, &b, &c, &d, &prefix, &extra) != 5 ||
        !validIP(a, b, c, d))
    {
        snprintf(result, sizeof(result),
                 "Invalid IP address. Enter CIDR format, e.g. 130.32.12.64/26");

        sendAll(client_fd, result, sizeof(result));
        close(client_fd);
        close(server_fd);
        return 0;
    }

    if (prefix < 1 || prefix > 30)
    {
        snprintf(result, sizeof(result),
                 "Invalid prefix. Enter a prefix between /1 and /30.");

        sendAll(client_fd, result, sizeof(result));
        close(client_fd);
        close(server_fd);
        return 0;
    }

    if (subnets < 1 || subnets > MAX_SUBNETS)
    {
        snprintf(result, sizeof(result),
                 "Invalid number of subnets. Enter between 1 and %d.",
                 MAX_SUBNETS);

        sendAll(client_fd, result, sizeof(result));
        close(client_fd);
        close(server_fd);
        return 0;
    }

    char className;

    if (a >= 1 && a <= 126)
        className = 'A';
    else if (a >= 128 && a <= 191)
        className = 'B';
    else if (a >= 192 && a <= 223)
        className = 'C';
    else
    {
        snprintf(result, sizeof(result),
                 "Only Class A, B and C addresses are supported.");

        sendAll(client_fd, result, sizeof(result));
        close(client_fd);
        close(server_fd);
        return 0;
    }

    int borrowedBits = 0;
    uint32_t totalSubnets = 1;

    while (totalSubnets < subnets)
    {
        totalSubnets *= 2;
        borrowedBits++;
    }

    int newPrefix = prefix + borrowedBits;

    if (newPrefix > 30)
    {
        snprintf(result, sizeof(result),
                 "Too many subnets for the given network.");

        sendAll(client_fd, result, sizeof(result));
        close(client_fd);
        close(server_fd);
        return 0;
    }

    int hostBits = 32 - newPrefix;

    uint32_t mask = 0xFFFFFFFFu << hostBits;
    uint32_t originalMask = 0xFFFFFFFFu << (32 - prefix);

    uint32_t inputIP = ipToNumber(a, b, c, d);
    uint32_t baseNetwork = inputIP & originalMask;

    uint32_t subnetSize = 1u << hostBits;

    char maskString[50];
    numberToIP(mask, maskString);

    int used = snprintf(result, sizeof(result),
        "SUBNETTING RESULT\n"
        "IP Address: %s\n"
        "Class: %c\n"
        "Original Prefix: /%d\n"
        "Number of Subnets: %u\n"
        "Borrowed Bits: %d\n"
        "New Prefix: /%d\n"
        "Subnet Mask: %s\n"
        "Addresses per Subnet: %u\n"
        "Usable Hosts per Subnet: %u\n\n"
        "Subnet ID              Broadcast ID\n",
        ip, className, prefix, totalSubnets,
        borrowedBits, newPrefix, maskString,
        subnetSize, subnetSize - 2);

    for (uint32_t i = 0; i < totalSubnets; i++)
    {
        uint32_t network = baseNetwork + i * subnetSize;
        uint32_t broadcast = network + subnetSize - 1;

        char networkString[50];
        char broadcastString[50];

        numberToIP(network, networkString);
        numberToIP(broadcast, broadcastString);

        used += snprintf(result + used, sizeof(result) - used,
                         "%u. %-21s %s\n",
                         i + 1, networkString, broadcastString);
    }

    if (sendAll(client_fd, result, sizeof(result)) < 0)
    {
        printf("Result sending failed.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    printf("Subnet table sent to client.\n");

    if (recvAll(client_fd, searchIP, sizeof(searchIP)) < 0)
    {
        printf("Search IP reception failed.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    printf("Search IP received: %s\n", searchIP);

    int sa, sb, sc, sd;

    if (sscanf(searchIP, "%d.%d.%d.%d%c",
               &sa, &sb, &sc, &sd, &extra) != 4 ||
        !validIP(sa, sb, sc, sd))
    {
        snprintf(searchResult, sizeof(searchResult),
                 "Invalid search IP address.");
    }
    else
    {
        uint32_t searchValue = ipToNumber(sa, sb, sc, sd);
        uint32_t calculatedNetwork = searchValue & mask;

        uint64_t endNetwork = (uint64_t)baseNetwork +
                              (uint64_t)totalSubnets * subnetSize;

        if (calculatedNetwork >= baseNetwork &&
            calculatedNetwork < endNetwork)
        {
            uint32_t subnetNumber =
                (calculatedNetwork - baseNetwork) / subnetSize + 1;

            uint32_t broadcast = calculatedNetwork + subnetSize - 1;

            char networkString[50];
            char broadcastString[50];
            char calculatedString[50];

            numberToIP(calculatedNetwork, networkString);
            numberToIP(broadcast, broadcastString);
            numberToIP(calculatedNetwork, calculatedString);

            snprintf(searchResult, sizeof(searchResult),
                "SUBNET FOUND\n"
                "IP Address: %s\n"
                "Subnet Number: %u\n"
                "Subnet ID: %s\n"
                "Broadcast ID: %s\n"
                "Subnet Mask: %s\n"
                "IP AND Mask Result: %s\n",
                searchIP, subnetNumber, networkString,
                broadcastString, maskString, calculatedString);
        }
        else
        {
            snprintf(searchResult, sizeof(searchResult),
                "SUBNET NOT FOUND\n"
                "IP Address: %s\n"
                "The IP does not belong to any generated subnet.\n",
                searchIP);
        }
    }

    sendAll(client_fd, searchResult, sizeof(searchResult));

    printf("Search result sent to client.\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
