
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 4096

int sendAll(int sock, const void *buffer, size_t length)
{
    size_t total = 0;

    while (total < length)
    {
        ssize_t n = send(sock, (const char *)buffer + total,
                         length - total, 0);

        if (n <= 0)
            return -1;

        total += n;
    }

    return 0;
}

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
    int sock;
    struct sockaddr_in server;

    char filepath[500];
    char filename[256] = {0};
    char buffer[BUFFER_SIZE];
    unsigned char sizeBytes[8];

    uint64_t fileSize;

    printf("TCP FILE TRANSFER - SENDER\n");
    printf("Enter file name: ");

    if (scanf("%499s", filepath) != 1)
        return 1;

    FILE *fp = fopen(filepath, "rb");

    if (fp == NULL)
    {
        perror("File not found");
        return 1;
    }

    char *baseName = strrchr(filepath, '/');
    baseName = (baseName == NULL) ? filepath : baseName + 1;

    if (strlen(baseName) == 0 ||
        strlen(baseName) >= sizeof(filename))
    {
        printf("Invalid filename.\n");
        fclose(fp);
        return 1;
    }

    strcpy(filename, baseName);

    fseek(fp, 0, SEEK_END);
    long fileLength = ftell(fp);
    rewind(fp);

    if (fileLength < 0)
    {
        printf("Unable to read file size.\n");
        fclose(fp);
        return 1;
    }

    fileSize = (uint64_t)fileLength;

    for (int i = 0; i < 8; i++)
        sizeBytes[7 - i] = (fileSize >> (i * 8)) & 255;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        fclose(fp);
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        perror("Connection failed");
        fclose(fp);
        close(sock);
        return 1;
    }

    printf("Connected to server!\n");

    if (sendAll(sock, filename, 256) < 0 ||
        sendAll(sock, sizeBytes, 8) < 0)
    {
        printf("Failed to send file information.\n");
        fclose(fp);
        close(sock);
        return 1;
    }

    size_t n;
    int failed = 0;

    while ((n = fread(buffer, 1, BUFFER_SIZE, fp)) > 0)
    {
        if (sendAll(sock, buffer, n) < 0)
        {
            failed = 1;
            break;
        }
    }

    if (ferror(fp))
        failed = 1;

    fclose(fp);

    if (failed)
    {
        printf("File sending failed.\n");
        close(sock);
        return 1;
    }

    char ack[2];

    if (recvAll(sock, ack, 2) == 0 &&
        memcmp(ack, "OK", 2) == 0)
    {
        printf("File sent successfully!\n");
        printf("File Name : %s\n", filename);
        printf("File Size : %llu bytes\n",
               (unsigned long long)fileSize);
    }
    else
    {
        printf("Server did not confirm file reception.\n");
    }

    close(sock);

    return 0;
}
