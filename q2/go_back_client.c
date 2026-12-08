
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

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
    int sock, packets, window;
    int mode, interval = 0;
    int lost_count = 0, lost[100];
    int manual_lost[1001] = {0};
    int dropped[1001] = {0};

    int base = 1, end, i, ack;
    int last_ack;
    int total_transmissions = 0;

    double TT, TP;
    double current_time = 0.0;
    double sent_time[1001] = {0};
    double timer_start, timer_expiry, timeout;

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("Connected to server.\n");

    printf("Enter Transmission Time (TT): ");
    scanf("%lf", &TT);

    printf("Enter Propagation Time (TP): ");
    scanf("%lf", &TP);

    printf("Enter total packets: ");
    scanf("%d", &packets);

    printf("Enter window size: ");
    scanf("%d", &window);

    if (TT <= 0 || TP < 0 || packets <= 0 ||
        packets > 1000 || window <= 0 || window > packets)
    {
        printf("Invalid input.\n");
        close(sock);
        return 1;
    }

    printf("\nPACKET LOSS OPTIONS\n");
    printf("1. Manual packet loss\n");
    printf("2. Every Nth packet lost\n");
    printf("3. Both manual and every Nth packet lost\n");
    printf("4. No packet loss\n");

    printf("Enter choice: ");
    scanf("%d", &mode);

    if (mode < 1 || mode > 4)
    {
        printf("Invalid choice.\n");
        close(sock);
        return 1;
    }

    if (mode == 1 || mode == 3)
    {
        printf("Enter number of manually lost packets: ");
        scanf("%d", &lost_count);

        if (lost_count < 0 || lost_count > 100)
        {
            printf("Invalid lost packet count.\n");
            close(sock);
            return 1;
        }

        printf("Enter packet numbers to lose: ");

        for (i = 0; i < lost_count; i++)
        {
            scanf("%d", &lost[i]);

            if (lost[i] < 1 || lost[i] > packets)
            {
                printf("Invalid packet number.\n");
                close(sock);
                return 1;
            }

            manual_lost[lost[i]] = 1;
        }
    }

    if (mode == 2 || mode == 3)
    {
        printf("Enter loss interval (2, 3, 4, 5...): ");
        scanf("%d", &interval);

        if (interval < 2 || interval > packets)
        {
            printf("Invalid interval.\n");
            close(sock);
            return 1;
        }
    }

    if (send_all(sock, &TT, sizeof(TT)) < 0 ||
        send_all(sock, &TP, sizeof(TP)) < 0 ||
        send_int(sock, packets) < 0)
    {
        printf("Configuration sending failed.\n");
        close(sock);
        return 1;
    }

    timeout = window * TT + 2 * TP;

    printf("\nGO-BACK-N SLIDING WINDOW PROTOCOL\n");
    printf("TT = %.2f\n", TT);
    printf("TP = %.2f\n", TP);
    printf("Window Size = %d\n", window);
    printf("Timer Duration = %.2f\n", timeout);

    while (base <= packets)
    {
        end = base + window - 1;

        if (end > packets)
            end = packets;

        printf("\n----------------------------------\n");
        printf("SENDER WINDOW: %d to %d\n", base, end);
        printf("----------------------------------\n");

        last_ack = base - 1;
        timer_start = current_time;
        timer_expiry = timer_start + timeout;

        printf("Timer started at: %.2f\n", timer_start);
        printf("Timer expires at: %.2f\n", timer_expiry);

        for (i = base; i <= end; i++)
        {
            int is_lost = 0;
            int manual_drop = 0;
            int interval_drop = 0;

            if (manual_lost[i] && !dropped[i])
                manual_drop = 1;

            if ((mode == 2 || mode == 3) &&
                i % interval == 0 && !dropped[i])
                interval_drop = 1;

            if (manual_drop || interval_drop)
                is_lost = 1;

            if (is_lost)
                dropped[i] = 1;

            sent_time[i] = current_time;

            printf("\nSender: Packet %d sent at %.2f\n",
                   i, sent_time[i]);

            if (manual_drop)
                printf("Manual loss: Packet %d\n", i);

            if (interval_drop)
                printf("Automatic loss: Every %dth packet\n", interval);

            if (send_int(sock, i) < 0 ||
                send_int(sock, is_lost) < 0 ||
                send_all(sock, &sent_time[i], sizeof(double)) < 0)
            {
                printf("Sending failed.\n");
                close(sock);
                return 1;
            }

            total_transmissions++;
            current_time += TT;
        }

        printf("\nWaiting for cumulative ACKs...\n");

        for (i = base; i <= end; i++)
        {
            if (recv_int(sock, &ack) < 0)
            {
                printf("ACK receiving failed.\n");
                close(sock);
                return 1;
            }

            printf("Sender: ACK %d received at %.2f\n",
                   ack, sent_time[i] + TT + 2 * TP);

            if (ack > last_ack)
                last_ack = ack;
        }

        if (last_ack >= end)
        {
            printf("\nAll packets in this window acknowledged.\n");

            if (current_time < sent_time[end] + TT + 2 * TP)
                current_time = sent_time[end] + TT + 2 * TP;

            base = end + 1;
        }
        else
        {
            base = last_ack + 1;

            printf("\nTIMEOUT OCCURRED!\n");

            if (current_time < timer_expiry)
                current_time = timer_expiry;

            printf("Timer expired at: %.2f\n", current_time);
            printf("Retransmitting outstanding packets %d to %d\n",
                   base, end);
        }
    }

    send_int(sock, -1);

    printf("\nTotal Transmissions = %d\n", total_transmissions);
    printf("Total Time = %.2f\n", current_time);
    printf("All packets transmitted successfully.\n");

    close(sock);

    return 0;
}
