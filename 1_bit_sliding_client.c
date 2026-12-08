
#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX 100

int main()
{
    int sock;
    struct sockaddr_in server;

    float TT, TP;
    float current_time = 0;
    float timer_start, timer_expiry;
    float ack_time;

    int packets;
    int seq = 0;
    int ack;

    int outstanding[MAX] = {0};
    int acknowledge[MAX] = {0};
    int transmitted[MAX] = {0};

    int i;

    printf("Enter Transmission Time (TT): ");
    scanf("%f", &TT);

    printf("Enter Propagation Time (TP): ");
    scanf("%f", &TP);

    printf("Enter total packets: ");
    scanf("%d", &packets);

    if(TT <= 0 || TP < 0 || packets < 1 || packets >= MAX)
    {
        printf("Invalid input\n");
        return 1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if(sock < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if(connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        printf("Connection failed\n");
        close(sock);
        return 1;
    }

    send(sock, &TT, sizeof(TT), 0);
    send(sock, &TP, sizeof(TP), 0);
    send(sock, &packets, sizeof(packets), 0);

    printf("\n1-BIT SLIDING WINDOW PROTOCOL\n");
    printf("\nSender Window Size = 1\n");

    for(i = 0; i < packets; i++)
    {
        outstanding[i] = 1;
        transmitted[i] = 1;

        timer_start = current_time;
        timer_expiry = timer_start + TT + 2 * TP;

        printf("\n------------------------------");
        printf("\nSender Window");
        printf("\nPacket = %d", i + 1);
        printf("\nSequence Number = %d", seq);
        printf("\nTransmitted[%d] = %d", i, transmitted[i]);
        printf("\nOutstanding[%d] = %d", i, outstanding[i]);
        printf("\nAcknowledge[%d] = %d", i, acknowledge[i]);
        printf("\nPacket sent at = %.2f", current_time);
        printf("\nTimer started at = %.2f", timer_start);
        printf("\nTimer expires at = %.2f", timer_expiry);

        send(sock, &i, sizeof(i), 0);
        send(sock, &seq, sizeof(seq), 0);
        send(sock, &timer_start, sizeof(timer_start), 0);

        current_time += TT;

        recv(sock, &ack, sizeof(ack), 0);

        ack_time = current_time + 2 * TP;

        if(ack == seq)
        {
            acknowledge[i] = 1;
            outstanding[i] = 0;

            printf("\nACK %d received", ack);
            printf("\nACK received at = %.2f", ack_time);
            printf("\nTimer stopped");
        }

        current_time = ack_time;

        printf("\n\nSender Arrays:");
        printf("\nTransmitted  : ");

        for(int j = 0; j <= i; j++)
            printf("%d ", transmitted[j]);

        printf("\nOutstanding  : ");

        for(int j = 0; j <= i; j++)
            printf("%d ", outstanding[j]);

        printf("\nAcknowledge  : ");

        for(int j = 0; j <= i; j++)
            printf("%d ", acknowledge[j]);

        seq = 1 - seq;
    }

    printf("\n\nAll packets transmitted and acknowledged.");
    printf("\nTotal Transmissions = %d", packets);
    printf("\nTotal Time = %.2f\n", current_time);

    int end = -1;
    send(sock, &end, sizeof(end), 0);

    close(sock);

    return 0;
}
