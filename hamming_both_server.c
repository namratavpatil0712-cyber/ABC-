
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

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

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server, client;

    int m, r, n;
    int h[1001] = {0};

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Binding failed");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        return 1;
    }

    printf("Waiting for transmitter...\n");

    socklen_t len = sizeof(client);

    client_fd = accept(server_fd, (struct sockaddr *)&client, &len);

    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    int values[3];

    if (recv_all(client_fd, values, sizeof(values)) < 0)
    {
        printf("Receiving failed.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    m = ntohl(values[0]);
    r = ntohl(values[1]);
    n = ntohl(values[2]);

    if (m <= 0 || m > 800 || m % 16 != 0 ||
        r <= 0 || r >= 10 || n != m + r || n > 1000 ||
        (1U << r) < (unsigned int)n + 1)
    {
        printf("Invalid data received.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    for (int i = 0; i <= n; i++)
    {
        int value;

        if (recv_all(client_fd, &value, sizeof(value)) < 0)
        {
            printf("Receiving failed.\n");
            close(client_fd);
            close(server_fd);
            return 1;
        }

        h[i] = ntohl(value);

        if (h[i] != 0 && h[i] != 1)
        {
            printf("Invalid Hamming code.\n");
            close(client_fd);
            close(server_fd);
            return 1;
        }
    }

    close(client_fd);

    printf("\n========== RECEIVER ==========\n");

    printf("\nReceived Hamming Code: ");

    for (int i = n; i >= 1; i--)
        printf("%d", h[i]);

    printf("\n");

    int error = 0;

    printf("\nParity Checks:\n");

    for (int p = 1; p <= n; p *= 2)
    {
        int parity = 0;

        printf("\nP%d check -> ", p);

        for (int i = 1; i <= n; i++)
        {
            if (i & p)
            {
                printf("%d ", i);
                parity ^= h[i];
            }
        }

        printf("\nParity Result = %d\n", parity);

        if (parity)
            error += p;
    }

    if (error == 0)
    {
        printf("\nNo error detected.\n");
    }
    else if (error > n)
    {
        printf("\nInvalid error position. Cannot correct.\n");
        close(server_fd);
        return 1;
    }
    else
    {
        printf("\nError detected at position: %d\n", error);

        h[error] ^= 1;

        printf("Corrected Hamming Code: ");

        for (int i = n; i >= 1; i--)
            printf("%d", h[i]);

        printf("\n");
    }

    char binary[801];
    int j = 0;

    for (int i = 1; i <= n; i++)
    {
        if ((i & (i - 1)) != 0)
            binary[j++] = h[i] + '0';
    }

    binary[j] = '\0';

    printf("\nOriginal ASCII Data: ");

    for (int i = 0; i < m; i += 16)
    {
        int ch = 0;

        for (int k = 0; k < 16; k++)
            ch = (ch << 1) | (binary[i + k] - '0');

        printf("%c", (unsigned char)ch);
    }

    printf("\n");

    close(server_fd);

    return 0;
}
