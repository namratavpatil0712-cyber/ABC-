
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>

#define PORT 9020
#define BUFFER_SIZE 1024
#define NAME_SIZE 256

int main()
{
    int sock;
    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);

    char buffer[BUFFER_SIZE];
    char filename[NAME_SIZE];
    char output_path[512];

    uint32_t expected_size, received = 0;
    uint32_t packet_no = 0;
    ssize_t n;

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    mkdir("received_files", 0755);

    printf("UDP File Receiver listening on port %d...\n", PORT);

    while (1)
    {
        printf("\nWaiting for a file...\n");

        // Receive filename
        n = recvfrom(sock, filename, NAME_SIZE - 1, 0,
                     (struct sockaddr *)&client, &client_len);

        if (n <= 0)
            continue;

        filename[n] = '\0';

        // Avoid directory traversal
        if (strchr(filename, '/') || strchr(filename, '\\')) {
            printf("Invalid filename received.\n");
            continue;
        }

        printf("\nReceiving file: %s\n", filename);

        // Receive file size
        n = recvfrom(sock, &expected_size, sizeof(expected_size), 0,
                     (struct sockaddr *)&client, &client_len);

        if (n != sizeof(expected_size)) {
            printf("File size receive failed.\n");
            continue;
        }

        expected_size = ntohl(expected_size);
        printf("Expected size: %u bytes\n", expected_size);

        snprintf(output_path, sizeof(output_path),
                 "received_files/%s", filename);

        FILE *fp = fopen(output_path, "wb");

        if (fp == NULL) {
            perror("File opening failed");
            continue;
        }

        received = 0;
        packet_no = 0;

        while (received < expected_size)
        {
            uint32_t received_packet;

            n = recvfrom(sock, buffer, sizeof(received_packet) +
                         BUFFER_SIZE, 0,
                         (struct sockaddr *)&client, &client_len);

            if (n < (ssize_t)sizeof(received_packet))
                continue;

            memcpy(&received_packet, buffer, sizeof(received_packet));
            received_packet = ntohl(received_packet);

            // ACK duplicate packets too
            if (received_packet == packet_no + 1) {
                size_t data_size = n - sizeof(received_packet);

                if (data_size > expected_size - received)
                    data_size = expected_size - received;

                if (fwrite(buffer + sizeof(received_packet), 1,
                           data_size, fp) != data_size) {
                    perror("File write failed");
                    break;
                }

                received += data_size;
                packet_no++;

                printf("Received packet %u (%zu bytes)\n",
                       packet_no, data_size);
            }

            // Send ACK
            uint32_t ack = htonl(packet_no);
            sendto(sock, &ack, sizeof(ack), 0,
                   (struct sockaddr *)&client, client_len);
        }

        fclose(fp);

        if (received == expected_size) {
            printf("\nFile saved to: %s\n", output_path);
            printf("Received %u of %u bytes.\n", received, expected_size);
            printf("Transfer completed successfully!\n");
        } else {
            printf("Transfer incomplete. Received %u of %u bytes.\n",
                   received, expected_size);
        }
    }

    close(sock);
    return 0;
}
