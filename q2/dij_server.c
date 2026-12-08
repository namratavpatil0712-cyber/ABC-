#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9090
#define MAX 10
#define BUFFER_SIZE 4096

int graph[MAX][MAX];
int dist[MAX], visited[MAX], parent[MAX];

void dijkstra(int n, int source)
{
    for (int i = 0; i < n; i++) {
        dist[i] = 999999;
        visited[i] = 0;
        parent[i] = -1;
    }

    dist[source] = 0;

    for (int count = 0; count < n - 1; count++) {
        int u = -1;

        for (int i = 0; i < n; i++) {
            if (!visited[i] &&
                (u == -1 || dist[i] < dist[u]))
                u = i;
        }

        if (u == -1 || dist[u] == 999999)
            break;

        visited[u] = 1;

        for (int v = 0; v < n; v++) {
            if (!visited[v] && graph[u][v] > 0 &&
                dist[u] + graph[u][v] < dist[v]) {

                dist[v] = dist[u] + graph[u][v];
                parent[v] = u;
            }
        }
    }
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

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server,
             sizeof(server)) < 0) {
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0) {
        perror("Listen failed");
        close(server_fd);
        return 1;
    }

    printf("OSPF TCP Server listening on port %d...\n", PORT);

    while (1) {
        client_fd = accept(server_fd, NULL, NULL);

        if (client_fd < 0) {
            perror("Accept failed");
            continue;
        }

        printf("\nClient connected.\n");

        int n, source;

        if (!receiveAll(client_fd, &n, sizeof(n)) ||
            n < 1 || n > MAX) {
            printf("Invalid router count.\n");
            close(client_fd);
            continue;
        }

        int valid = 1;

        for (int i = 0; i < n && valid; i++) {
            for (int j = 0; j < n; j++) {
                if (!receiveAll(client_fd, &graph[i][j],
                                sizeof(int))) {
                    valid = 0;
                    break;
                }
            }
        }

        if (!valid ||
            !receiveAll(client_fd, &source, sizeof(source)) ||
            source < 0 || source >= n) {
            printf("Invalid data received.\n");
            close(client_fd);
            continue;
        }

        dijkstra(n, source);

        char result[BUFFER_SIZE];
        int offset = 0;

        offset += snprintf(result + offset,
                           sizeof(result) - offset,
                           "\n========== OSPF ROUTING TABLE ==========\n");
        offset += snprintf(result + offset,
                           sizeof(result) - offset,
                           "Router\tCost\tNext Hop\n");

        for (int i = 0; i < n; i++) {
            char nextHop[10] = "-";

            if (i != source && dist[i] != 999999) {
                int hop = i;

                while (parent[hop] != source &&
                       parent[hop] != -1) {
                    hop = parent[hop];
                }

                if (parent[hop] == source)
                    snprintf(nextHop, sizeof(nextHop), "%c",
                             'A' + hop);
            }

            if (dist[i] == 999999) {
                offset += snprintf(result + offset,
                    sizeof(result) - offset,
                    "%c\tINF\t-\n", 'A' + i);
            } else {
                offset += snprintf(result + offset,
                    sizeof(result) - offset,
                    "%c\t%d\t%s\n", 'A' + i,
                    dist[i], nextHop);
            }
        }

        offset += snprintf(result + offset,
                           sizeof(result) - offset,
                           "========================================\n");

        int length = offset;

        if (sendAll(client_fd, &length, sizeof(length)) &&
            sendAll(client_fd, result, length)) {
            printf("Routing table sent successfully.\n");
        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}
