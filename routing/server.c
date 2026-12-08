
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

int graph[MAX][MAX], n;

int recvAll(int sock, void *data, int size)
{
    int total = 0, bytes;

    while (total < size)
    {
        bytes = recv(sock, (char *)data + total,
                     size - total, 0);

        if (bytes <= 0)
            return 0;

        total += bytes;
    }

    return 1;
}

int sendAll(int sock, void *data, int size)
{
    int total = 0, bytes;

    while (total < size)
    {
        bytes = send(sock, (char *)data + total,
                     size - total, 0);

        if (bytes <= 0)
            return 0;

        total += bytes;
    }

    return 1;
}

void dijkstra(int source, int ospf, char result[])
{
    int dist[MAX], visited[MAX], parent[MAX];
    int i, j, count, min, next;
    char temp[200];

    for (i = 0; i < n; i++)
    {
        dist[i] = INF;
        visited[i] = 0;
        parent[i] = -1;
    }

    dist[source] = 0;

    for (count = 0; count < n; count++)
    {
        min = INF;
        next = -1;

        for (i = 0; i < n; i++)
        {
            if (!visited[i] && dist[i] < min)
            {
                min = dist[i];
                next = i;
            }
        }

        if (next == -1)
            break;

        visited[next] = 1;

        for (j = 0; j < n; j++)
        {
            if (!visited[j] && graph[next][j] != INF &&
                dist[next] + graph[next][j] < dist[j])
            {
                dist[j] = dist[next] + graph[next][j];
                parent[j] = next;
            }
        }
    }

    if (ospf)
        strcat(result, "\n--- OSPF ROUTING TABLE ---\nRouter\tCost\tNext Hop\n");
    else
        strcat(result, "\n--- SHORTEST PATH ROUTING ---\nRouter\tDistance\n");

    for (i = 0; i < n; i++)
    {
        if (ospf)
        {
            if (i == source)
                snprintf(temp, sizeof(temp), "%d\t0\t-\n", i);
            else if (dist[i] == INF)
                snprintf(temp, sizeof(temp), "%d\tINF\tUnreachable\n", i);
            else
            {
                int hop = i;

                while (parent[hop] != source && parent[hop] != -1)
                    hop = parent[hop];

                snprintf(temp, sizeof(temp), "%d\t%d\t%d\n",
                         i, dist[i], hop);
            }
        }
        else
        {
            if (dist[i] == INF)
                snprintf(temp, sizeof(temp), "%d\tUnreachable\n", i);
            else
                snprintf(temp, sizeof(temp), "%d\t%d\n", i, dist[i]);
        }

        strcat(result, temp);
    }
}

void RIP(char result[])
{
    int dist[MAX][MAX];
    int i, j, k, updated;
    char temp[200];

    for (i = 0; i < n; i++)
    {
        for (j = 0; j < n; j++)
            dist[i][j] = graph[i][j];

        dist[i][i] = 0;
    }

    do
    {
        updated = 0;

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                for (k = 0; k < n; k++)
                {
                    if (graph[i][k] != INF &&
                        dist[k][j] != INF &&
                        graph[i][k] + dist[k][j] < dist[i][j])
                    {
                        dist[i][j] = graph[i][k] + dist[k][j];
                        updated = 1;
                    }
                }
            }
        }

    } while (updated);

    strcat(result, "\n--- RIP ROUTING TABLES ---\n");

    for (i = 0; i < n; i++)
    {
        snprintf(temp, sizeof(temp),
                 "\nRouter %d:\nDestination\tCost\n", i);
        strcat(result, temp);

        for (j = 0; j < n; j++)
        {
            if (dist[i][j] == INF)
                snprintf(temp, sizeof(temp), "%d\t\tUnreachable\n", j);
            else
                snprintf(temp, sizeof(temp), "%d\t\t%d\n",
                         j, dist[i][j]);

            strcat(result, temp);
        }
    }
}

int main()
{
    int server_sock, client_sock;
    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);

    int choice, source, i, j;
    char result[SIZE];

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_sock, (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("Bind failed");
        return 1;
    }

    listen(server_sock, 5);

    printf("TCP Routing Server listening on port %d...\n", PORT);

    while (1)
    {
        client_sock = accept(server_sock,
                             (struct sockaddr *)&client,
                             &client_len);

        if (client_sock < 0)
            continue;

        printf("\nClient connected!\n");

        if (!recvAll(client_sock, &n, sizeof(n)) ||
            !recvAll(client_sock, &choice, sizeof(choice)) ||
            !recvAll(client_sock, &source, sizeof(source)))
        {
            close(client_sock);
            continue;
        }

        if (n < 1 || n > MAX || choice < 1 || choice > 3)
        {
            close(client_sock);
            continue;
        }

        int valid = 1;

        for (i = 0; i < n && valid; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (!recvAll(client_sock, &graph[i][j],
                             sizeof(int)))
                {
                    valid = 0;
                    break;
                }
            }
        }

        if (!valid)
        {
            close(client_sock);
            continue;
        }

        result[0] = '\0';

        if (choice == 1 || choice == 3)
        {
            if (source < 0 || source >= n)
            {
                strcpy(result, "Invalid source router.\n");
            }
            else
            {
                dijkstra(source, choice == 3, result);
            }
        }
        else
        {
            RIP(result);
        }

        int length = strlen(result);

        sendAll(client_sock, &length, sizeof(length));
        sendAll(client_sock, result, length);

        printf("Routing result sent to client.\n");

        close(client_sock);
    }

    close(server_sock);
    return 0;
}
