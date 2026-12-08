
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock, total_packets, window;
    int lost_count, lost[20];
    int ack, packet, lost_flag;
    int i, j, base, end;
    int acked[1001] = {0};
    int dropped[1001] = {0};
    int total_transmissions = 0;

    float TT, TP;
    float current_time = 0.0;
    float sent_time[1001] = {0};
    float timer_start[1001] = {0};
    float timer_expiry[1001] = {0};
    float timeout;

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr *)&server, sizeof(server));

    printf("Connected to receiver.\n");

    printf("Enter Transmission Time (TT): ");
    scanf("%f", &TT);

    printf("Enter Propagation Time (TP): ");
    scanf("%f", &TP);

    printf("Enter total packets: ");
    scanf("%d", &total_packets);

    printf("Enter window size: ");
    scanf("%d", &window);

    if(TT <= 0 || TP < 0 || total_packets < 1 ||
       total_packets > 1000 || window < 1 ||
       window > total_packets)
    {
        printf("Invalid input.\n");
        close(sock);
        return 1;
    }

    printf("Enter number of lost packets: ");
    scanf("%d", &lost_count);

    if(lost_count < 0 || lost_count > 20)
    {
        printf("Invalid loss count.\n");
        close(sock);
        return 1;
    }

    for(i = 0; i < lost_count; i++)
    {
        printf("Enter lost packet number %d: ", i + 1);
        scanf("%d", &lost[i]);

        if(lost[i] < 1 || lost[i] > total_packets)
        {
            printf("Invalid packet number.\n");
            close(sock);
            return 1;
        }
    }

    send(sock, &total_packets, sizeof(total_packets), 0);
    send(sock, &window, sizeof(window), 0);
    send(sock, &TT, sizeof(TT), 0);
    send(sock, &TP, sizeof(TP), 0);

    timeout = TT + (2 * TP);

    base = 1;

    while(base <= total_packets)
    {
        end = base + window - 1;

        if(end > total_packets)
            end = total_packets;

        printf("\n\nSENDER WINDOW: %d to %d\n", base, end);

        for(i = base; i <= end; i++)
        {
            if(acked[i] == 0 && sent_time[i] == 0)
            {
                lost_flag = 0;

                for(j = 0; j < lost_count; j++)
                {
                    if(i == lost[j] && dropped[i] == 0)
                    {
                        lost_flag = 1;
                        dropped[i] = 1;
                        break;
                    }
                }

                packet = i;
                sent_time[i] = current_time;
                timer_start[i] = current_time;
                timer_expiry[i] = current_time + timeout;

                printf("\nSending Packet %d", packet);
                printf("\nSent at       : %.2f", sent_time[i]);
                printf("\nTimer started : %.2f", timer_start[i]);
                printf("\nTimer expires : %.2f", timer_expiry[i]);

                send(sock, &packet, sizeof(packet), 0);
                send(sock, &lost_flag, sizeof(lost_flag), 0);
                send(sock, &sent_time[i], sizeof(float), 0);

                total_transmissions++;
                current_time += TT;
            }
        }

        for(i = base; i <= end; i++)
        {
            if(acked[i] == 0)
            {
                recv(sock, &ack, sizeof(ack), 0);

                if(ack > 0 && ack <= total_packets)
                {
                    acked[ack] = 1;

                    printf("\nACK %d received", ack);
                    printf("\nTimer stopped for Packet %d", ack);
                }
            }
        }

        printf("\n\nSENDER WINDOW STATUS:");

        for(i = base; i <= end; i++)
        {
            printf("\nPacket %d : %s",
                   i, acked[i] ? "ACK received" : "Waiting for ACK");
        }

        for(i = base; i <= end; i++)
        {
            if(acked[i] == 0)
            {
                packet = i;
                lost_flag = 0;

                sent_time[i] = current_time;
                timer_start[i] = current_time;
                timer_expiry[i] = current_time + timeout;

                printf("\n\nTimer expired for Packet %d", i);
                printf("\nRetransmitting Packet %d", i);
                printf("\nSent at       : %.2f", sent_time[i]);
                printf("\nTimer started : %.2f", timer_start[i]);
                printf("\nTimer expires : %.2f", timer_expiry[i]);

                send(sock, &packet, sizeof(packet), 0);
                send(sock, &lost_flag, sizeof(lost_flag), 0);
                send(sock, &sent_time[i], sizeof(float), 0);

                total_transmissions++;
                current_time += TT;

                recv(sock, &ack, sizeof(ack), 0);

                if(ack == packet)
                {
                    acked[packet] = 1;
                    printf("\nACK %d received", ack);
                }
            }
        }

        while(base <= total_packets && acked[base] == 1)
            base++;

        if(base <= total_packets)
        {
            for(i = base; i <= end; i++)
            {
                if(acked[i] == 0)
                {
                    current_time = timer_expiry[i];
                    break;
                }
            }
        }
    }

    packet = -1;
    send(sock, &packet, sizeof(packet), 0);

    printf("\n\nAll packets acknowledged successfully.");
    printf("\nTotal Transmissions = %d", total_transmissions);
    printf("\nTotal Time = %.2f\n", current_time);

    close(sock);

    return 0;
}
