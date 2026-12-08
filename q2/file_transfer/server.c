
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 4096

int recvAll(int sock, void *buffer, size_t length)
{
    size_t total = 0;

    while (total < length)
    {
        ssize_t n = recv(sock, (char *)buffer + total,
                         length - total, 0);

        if (n <= 0)
            return -1;

        total += n;
    }

    return 0;
}

int main()
{
    int serverSock, clientSock;
    struct sockaddr_in server;
    char filename[256];
    char buffer[BUFFER_SIZE];
    unsigned char sizeBytes[8];
    uint64_t fileSize = 0;

    serverSock = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSock, (struct sockaddr *)&server,
             sizeof(server)) < 0)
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

    printf("TCP FILE RECEIVER\n");
    printf("Server waiting on port %d...\n", PORT);

    while (1)
    {
        clientSock = accept(serverSock, NULL, NULL);

        if (clientSock < 0)
        {
            perror("Accept failed");
            continue;
        }

        printf("\nClient connected!\n");

        if (recvAll(clientSock, filename, 256) < 0 ||
            recvAll(clientSock, sizeBytes, 8) < 0)
        {
            printf("Failed to receive file information.\n");
            close(clientSock);
            continue;
        }

        filename[255] = '\0';

        if (filename[0] == '\0' ||
            strchr(filename, '/') ||
            strchr(filename, '\\'))
        {
            printf("Invalid filename.\n");
            close(clientSock);
            continue;
        }

        for (int i = 0; i < 8; i++)
            fileSize = (fileSize << 8) | sizeBytes[i];

        if (fileSize > 1000000000ULL)
        {
            printf("File too large.\n");
            close(clientSock);
            continue;
        }

        char outputName[300];

        snprintf(outputName, sizeof(outputName),
                 "received_%s", filename);

        FILE *fp = fopen(outputName, "wb");

        if (fp == NULL)
        {
            perror("File creation failed");
            close(clientSock);
            continue;
        }

        uint64_t received = 0;
        int failed = 0;

        while (received < fileSize)
        {
            size_t chunk = (fileSize - received > BUFFER_SIZE)
                           ? BUFFER_SIZE
                           : (size_t)(fileSize - received);

            ssize_t n = recv(clientSock, buffer, chunk, 0);

            if (n <= 0)
            {
                failed = 1;
                break;
            }

            if (fwrite(buffer, 1, n, fp) != (size_t)n)
            {
                failed = 1;
                break;
            }

            received += n;
        }

        fclose(fp);

        if (failed)
        {
            printf("File transfer failed.\n");
            remove(outputName);
        }
        else
        {
            printf("File received successfully!\n");
            printf("File Name : %s\n", outputName);
            printf("File Size : %llu bytes\n",
                   (unsigned long long)fileSize);

            if (send(clientSock, "OK", 2, 0) != 2)
                printf("Acknowledgement failed.\n");
        }

        close(clientSock);
        printf("Waiting for next file...\n");
    }

    close(serverSock);
    return 0;
}
