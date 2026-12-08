
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define MAX 20
#define INF 99999
#define SIZE 10000

int main()
{
    int sock;
    struct sockaddr_in server;

    int graph[MAX][MAX];
    int n, choice, source;
    int length, i, j;

    char server_ip[50];
    char result[SIZE + 1];

    printf("Enter Server IP Address: ");
    scanf("%49s", server_ip);

    printf("\nEnter number of routers: ");
    scanf("%d", &n);

    if (n < 1 || n > MAX)
    {
        printf("Invalid number of routers!\n");
        return 1;
    }

    printf("\nEnter cost matrix (0 for no connection):\n");

    for (i = 0; i < n; i++)
    {
        for (j = 0; j < n; j++)
        {
            scanf("%d", &graph[i][j]);

            if (graph[i][j] < 0)
            {
                printf("Negative costs are not supported.\n");
                return 1;
            }

            if (i != j && graph[i][j] == 0)
                graph[i][j] = INF;
        }
    }

    printf("\n========== NETWORK ROUTING ==========\n");
    printf("1. Shortest Path Routing (Dijkstra)\n");
    printf("2. RIP (Bellman-Ford)\n");
    printf("3. OSPF (Dijkstra)\n");

    printf("Enter your choice: ");
    scanf("%d", &choice);

    if (choice < 1 || choice > 3)
    {
        printf("Invalid choice!\n");
        return 1;
    }

    source = 0;

    if (choice == 1 || choice == 3)
    {
        printf("Enter source router (0 to %d): ", n - 1);
        scanf("%d", &source);

        if (source < 0 || source >= n)
        {
            printf("Invalid source router!\n");
            return 1;
        }
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if (inet_pton(AF_INET, server_ip, &server.sin_addr) <= 0)
    {
        printf("Invalid IP address!\n");
        close(sock);
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    send(sock, &n, sizeof(n), 0);
    send(sock, &choice, sizeof(choice), 0);
    send(sock, &source, sizeof(source), 0);

    for (i = 0; i < n; i++)
    {
        for (j = 0; j < n; j++)
        {
            send(sock, &graph[i][j], sizeof(int), 0);
        }
    }

    if (recv(sock, &length, sizeof(length), MSG_WAITALL) != sizeof(length) ||
        length < 0 || length > SIZE)
    {
        printf("Invalid response from server.\n");
        close(sock);
        return 1;
    }

    if (recv(sock, result, length, MSG_WAITALL) != length)
    {
        printf("Failed to receive routing result.\n");
        close(sock);
        return 1;
    }

    result[length] = '\0';

    printf("\n========== SERVER RESPONSE ==========\n");
    printf("%s", result);

    close(sock);
    return 0;
}
