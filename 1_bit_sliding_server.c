
#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX 100

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server, client;

    socklen_t len = sizeof(client);

    float TT, TP;
    float sent_time, received_time;
    float ack_sent_time, ack_received_time;

    int packets;
    int packet, seq, ack;
    int expected = 0;

    int outstanding[MAX] = {0};
    int acknowledge[MAX] = {0};
    int transmitted[MAX] = {0};

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if(server_fd < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if(bind(server_fd, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        printf("Bind failed\n");
        close(server_fd);
        return 1;
    }

    listen(server_fd, 5);

    printf("Receiver waiting...\n");

    client_fd = accept(server_fd, (struct sockaddr *)&client, &len);

    if(client_fd < 0)
    {
        printf("Accept failed\n");
        close(server_fd);
        return 1;
    }

    recv(client_fd, &TT, sizeof(TT), 0);
    recv(client_fd, &TP, sizeof(TP), 0);
    recv(client_fd, &packets, sizeof(packets), 0);

    printf("\n1-BIT SLIDING WINDOW PROTOCOL");
    printf("\nTT = %.2f", TT);
    printf("\nTP = %.2f", TP);
    printf("\nReceiver Window Size = 1\n");

    while(1)
    {
        recv(client_fd, &packet, sizeof(packet), 0);

        if(packet == -1)
            break;

        recv(client_fd, &seq, sizeof(seq), 0);
        recv(client_fd, &sent_time, sizeof(sent_time), 0);

        received_time = sent_time + TT + TP;

        printf("\n------------------------------");
        printf("\nReceiver Window");
        printf("\nPacket = %d", packet + 1);
        printf("\nSequence Number = %d", seq);
        printf("\nPacket received at = %.2f", received_time);

        transmitted[packet] = 1;

        if(seq == expected)
        {
            printf("\nPacket accepted");

            outstanding[packet] = 0;
            acknowledge[packet] = 1;

            ack = seq;
            expected = 1 - expected;
        }
        else
        {
            printf("\nDuplicate packet received");

            ack = 1 - expected;
        }

        ack_sent_time = received_time;
        ack_received_time = ack_sent_time + TP;

        printf("\nACK sent at = %.2f", ack_sent_time);
        printf("\nACK received at sender = %.2f", ack_received_time);

        send(client_fd, &ack, sizeof(ack), 0);

        printf("\n\nReceiver Arrays:");
        printf("\nTransmitted  : ");

        for(int j = 0; j <= packet; j++)
            printf("%d ", transmitted[j]);

        printf("\nOutstanding  : ");

        for(int j = 0; j <= packet; j++)
            printf("%d ", outstanding[j]);

        printf("\nAcknowledge  : ");

        for(int j = 0; j <= packet; j++)
            printf("%d ", acknowledge[j]);
    }

    printf("\n\nAll packets received successfully.\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
