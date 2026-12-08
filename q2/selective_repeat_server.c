
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int server_fd, client_fd;
    int packet, lost, ack;
    int total_packets, window;
    int received[1001] = {0};
    int expected = 1;
    int i;

    float TT, TP;
    float sent_time, received_time;
    float ack_sent_time, ack_received_time;

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));

    listen(server_fd, 1);

    printf("Receiver waiting...\n");

    client_fd = accept(server_fd, (struct sockaddr *)&client, &len);

    printf("Sender connected.\n");

    recv(client_fd, &total_packets, sizeof(total_packets), 0);
    recv(client_fd, &window, sizeof(window), 0);
    recv(client_fd, &TT, sizeof(TT), 0);
    recv(client_fd, &TP, sizeof(TP), 0);

    while(1)
    {
        recv(client_fd, &packet, sizeof(packet), 0);

        if(packet == -1)
            break;

        recv(client_fd, &lost, sizeof(lost), 0);
        recv(client_fd, &sent_time, sizeof(float), 0);

        received_time = sent_time + TT + TP;
        ack_sent_time = received_time + TT;
        ack_received_time = ack_sent_time + TP;

        printf("\n\nRECEIVER WINDOW: %d to %d",
               expected,
               expected + window - 1);

        printf("\nPacket %d sent at     : %.2f", packet, sent_time);
        printf("\nPacket %d received at : %.2f", packet, received_time);

        if(lost == 1)
        {
            printf("\nPacket %d LOST", packet);
            ack = -1;
        }
        else if(packet >= expected && packet < expected + window)
        {
            if(received[packet] == 0)
            {
                received[packet] = 1;
                printf("\nPacket %d accepted and buffered", packet);
            }
            else
            {
                printf("\nDuplicate Packet %d received", packet);
            }

            ack = packet;

            while(expected <= total_packets && received[expected] == 1)
                expected++;
        }
        else if(packet < expected && packet >= 1)
        {
            printf("\nDuplicate Packet %d received", packet);
            ack = packet;
        }
        else
        {
            printf("\nPacket %d outside receiver window", packet);
            ack = -1;
        }

        if(ack != -1)
        {
            printf("\nACK %d sent at      : %.2f", ack, ack_sent_time);
            printf("\nACK %d received at  : %.2f", ack, ack_received_time);
        }

        send(client_fd, &ack, sizeof(ack), 0);

        printf("\nReceiver next expected packet: %d", expected);
    }

    printf("\n\nAll packets received successfully.");

    printf("\nReceived packets: ");

    for(i = 1; i <= total_packets; i++)
    {
        if(received[i])
            printf("%d ", i);
    }

    printf("\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
