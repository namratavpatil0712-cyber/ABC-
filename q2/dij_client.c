#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9090
#define MAX 10
#define BUFFER_SIZE 4096

int sendAll(int sock, const void *data, int size)
{
    int total = 0;

    while (total < size) {
        int s = send(sock, (char *)data + total,
                     size - total, 0);
        if (s <= 0) return 0;
        total += s;
    }

    return 1;
}

int receiveAll(int sock, void *data, int size)
{
    int total = 0;

    while (total < size) {
        int r = recv(sock, (char *)data + total,
                     size - total, 0);
        if (r <= 0) return 0;
        total += r;
    }

    return 1;
}

int main()
{
    int sock, n, source;
    int graph[MAX][MAX];
    char ip[50];

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    printf("Enter Server IP Address: ");
    scanf("%49s", ip);

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if (inet_pton(AF_INET, ip, &server.sin_addr) <= 0) {
        printf("Invalid IP address.\n");
        close(sock);
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0) {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("\nConnected to OSPF Server!\n");

    printf("Enter number of routers (1-%d): ", MAX);
    scanf("%d", &n);

    if (n < 1 || n > MAX) {
        printf("Invalid number of routers.\n");
        close(sock);
        return 1;
    }

    printf("\nEnter adjacency matrix:\n");
    printf("Enter 0 if there is no direct connection.\n");

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            printf("Cost from %c to %c: ",
                   'A' + i, 'A' + j);

            scanf("%d", &graph[i][j]);

            if (graph[i][j] < 0) {
                printf("Negative cost is not allowed.\n");
                close(sock);
                return 1;
            }
        }
    }

    printf("\nEnter source router (0 to %d): ", n - 1);
    scanf("%d", &source);

    if (source < 0 || source >= n) {
        printf("Invalid source router.\n");
        close(sock);
        return 1;
    }

    if (!sendAll(sock, &n, sizeof(n))) {
        printf("Sending failed.\n");
        close(sock);
        return 1;
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (!sendAll(sock, &graph[i][j], sizeof(int))) {
                printf("Sending failed.\n");
                close(sock);
                return 1;
            }
        }
    }

    if (!sendAll(sock, &source, sizeof(source))) {
        printf("Sending failed.\n");
        close(sock);
        return 1;
    }

    int length;
    char result[BUFFER_SIZE];

    if (!receiveAll(sock, &length, sizeof(length)) ||
        length < 0 || length >= BUFFER_SIZE) {
        printf("Invalid server response.\n");
        close(sock);
        return 1;
    }

    if (!receiveAll(sock, result, length)) {
        printf("Receiving failed.\n");
        close(sock);
        return 1;
    }

    result[length] = '\0';

    printf("\n%s\n", result);

    close(sock);
    return 0;
}
