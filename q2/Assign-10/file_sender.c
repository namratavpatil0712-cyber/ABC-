
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

#define PORT 9020
#define BUFFER_SIZE 1024
#define NAME_SIZE 256
#define MAX_RETRIES 10

int main()
{
    int sock;
    struct sockaddr_in server;
    socklen_t server_len = sizeof(server);

    char filename[NAME_SIZE];
    char buffer[BUFFER_SIZE + sizeof(uint32_t)];
    char server_ip[50];

    uint32_t packet_no = 0;
    uint32_t file_size, network_size;
    uint32_t ack;

    ssize_t n;

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    // ACK timeout: 1 second
    struct timeval timeout;
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    printf("Enter receiver IP address: ");
    scanf("%49s", server_ip);

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if (inet_pton(AF_INET, server_ip, &server.sin_addr) <= 0) {
        printf("Invalid IP address.\n");
        close(sock);
        return 1;
    }

    while (1)
    {
        printf("\nEnter file name (or exit): ");
        scanf("%255s", filename);

        if (strcmp(filename, "exit") == 0)
            break;

        // Open file in binary mode
        FILE *fp = fopen(filename, "rb");

        if (fp == NULL) {
            perror("File opening failed");
            continue;
        }

        // Find file size
        fseek(fp, 0, SEEK_END);
        file_size = (uint32_t)ftell(fp);
        rewind(fp);

        printf("File size: %u bytes\n", file_size);

        // Send filename
        sendto(sock, filename, strlen(filename), 0,
               (struct sockaddr *)&server, server_len);

        // Send file size
        network_size = htonl(file_size);
        sendto(sock, &network_size, sizeof(network_size), 0,
               (struct sockaddr *)&server, server_len);

        packet_no = 0;

        while (1)
        {
            size_t bytes_read = fread(buffer + sizeof(uint32_t),
                                      1, BUFFER_SIZE, fp);

            if (bytes_read == 0)
                break;

            uint32_t packet = htonl(packet_no + 1);
            memcpy(buffer, &packet, sizeof(packet));

            int success = 0;

            for (int retry = 0; retry < MAX_RETRIES; retry++)
            {
                sendto(sock, buffer, sizeof(uint32_t) + bytes_read, 0,
                       (struct sockaddr *)&server, server_len);

                n = recvfrom(sock, &ack, sizeof(ack), 0, NULL, NULL);

                if (n == sizeof(ack) && ntohl(ack) == packet_no + 1) {
                    success = 1;
                    break;
                }

                printf("Retrying packet %u...\n", packet_no + 1);
            }

            if (!success) {
                printf("Packet %u failed. Transfer stopped.\n",
                       packet_no + 1);
                break;
            }

            packet_no++;
        }

        fclose(fp);

        if (feof(fp))
            printf("File transfer completed.\n");
        else
            printf("File transfer ended. Check receiver output.\n");
    }

    close(sock);
    return 0;
}
