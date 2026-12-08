
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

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

int main()
{
    int sock;
    struct sockaddr_in server;

    int m, r = 0, n;
    char input[50];
    char data[800];
    int h[1001] = {0};

    printf("Enter message: ");
    scanf("%49s", input);

    data[0] = '\0';

    for (int i = 0; input[i] != '\0'; i++)
    {
        unsigned char ch = input[i];

        for (int j = 15; j >= 0; j--)
        {
            char bit = (j >= 8) ? '0' :
                       ((ch & (1 << j)) ? '1' : '0');

            int len = strlen(data);
            data[len] = bit;
            data[len + 1] = '\0';
        }
    }

    m = strlen(data);

    while ((1 << r) < m + r + 1)
        r++;

    n = m + r;

    int j = 0;

    for (int i = 1; i <= n; i++)
    {
        if ((i & (i - 1)) != 0)
            h[i] = data[j++] - '0';
    }

    for (int p = 1; p <= n; p *= 2)
    {
        int parity = 0;

        for (int i = 1; i <= n; i++)
        {
            if (i & p)
                parity ^= h[i];
        }

        h[p] = parity;
    }

    printf("\n========== TRANSMITTER ==========\n");

    printf("\n16-bit ASCII Data: %s\n", data);
    printf("\nData Bits: %d", m);
    printf("\nParity Bits: %d", r);
    printf("\nTotal Bits: %d\n", n);

    printf("\nPosition : ");

    for (int i = n; i >= 1; i--)
        printf("%2d ", i);

    printf("\nValue    : ");

    for (int i = n; i >= 1; i--)
        printf("%2d ", h[i]);

    printf("\n\nHamming Code: ");

    for (int i = n; i >= 1; i--)
        printf("%d", h[i]);

    printf("\n");

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        printf("Socket creation failed.\n");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        printf("Connection failed.\n");
        close(sock);
        return 1;
    }

    int values[3];

    values[0] = htonl(m);
    values[1] = htonl(r);
    values[2] = htonl(n);

    if (send_all(sock, values, sizeof(values)) < 0)
    {
        printf("Sending failed.\n");
        close(sock);
        return 1;
    }

    for (int i = 0; i <= n; i++)
    {
        int value = htonl(h[i]);

        if (send_all(sock, &value, sizeof(value)) < 0)
        {
            printf("Sending failed.\n");
            close(sock);
            return 1;
        }
    }

    printf("\nHamming code sent to receiver.\n");

    close(sock);

    return 0;
}
