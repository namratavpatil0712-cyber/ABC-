
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080

int send_all(int sock, void *buffer, int size)
{
    int total = 0, n;

    while (total < size)
    {
        n = send(sock, (char *)buffer + total, size - total, 0);
        if (n <= 0)
            return -1;
        total += n;
    }

    return total;
}

int recv_all(int sock, void *buffer, int size)
{
    int total = 0, n;

    while (total < size)
    {
        n = recv(sock, (char *)buffer + total, size - total, 0);
        if (n <= 0)
            return -1;
        total += n;
    }

    return total;
}

int send_int(int sock, int value)
{
    int data = htonl(value);
    return send_all(sock, &data, sizeof(data));
}

int recv_int(int sock, int *value)
{
    int data;

    if (recv_all(sock, &data, sizeof(data)) < 0)
        return -1;

    *value = ntohl(data);
    return 0;
}

int main()
{
    int server_fd, client_fd;
    int packet, lost, ack;
    int expected = 1, packets;

    double TT, TP, sent_time, receive_time;

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("Binding failed");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 1) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        return 1;
    }

    printf("Server waiting for connection...\n");

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &len);

    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    printf("Client connected.\n");

    if (recv_all(client_fd, &TT, sizeof(TT)) < 0 ||
        recv_all(client_fd, &TP, sizeof(TP)) < 0 ||
        recv_int(client_fd, &packets) < 0)
    {
        printf("Configuration receiving failed.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    printf("TT = %.2f\n", TT);
    printf("TP = %.2f\n", TP);
    printf("Total Packets = %d\n", packets);

    printf("\nGO-BACK-N RECEIVER\n");

    while (1)
    {
        if (recv_int(client_fd, &packet) < 0)
            break;

        if (packet == -1)
            break;

        if (recv_int(client_fd, &lost) < 0 ||
            recv_all(client_fd, &sent_time, sizeof(double)) < 0)
            break;

        receive_time = sent_time + TT + TP;

        printf("\nReceiver: Packet %d arrived at %.2f\n",
               packet, receive_time);

        if (lost == 1)
        {
            printf("Receiver: Packet %d LOST\n", packet);
        }
        else if (packet == expected)
        {
            printf("Receiver: Packet %d received successfully\n",
                   packet);
            expected++;
        }
        else
        {
            printf("Receiver: Packet %d discarded (out of order)\n",
                   packet);
        }

        ack = expected - 1;

        printf("Receiver: Cumulative ACK %d sent at %.2f\n",
               ack, receive_time);

        if (send_int(client_fd, ack) < 0)
            break;
    }

    printf("\nAll packets received successfully.\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
