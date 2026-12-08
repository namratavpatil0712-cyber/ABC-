#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int server_fd, client_fd;

    char data[200];
    char stuffed[400];

    char flag = 'F';
    char esc = 'E';

    int i = 0;
    int k = 0;

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8081);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));

    listen(server_fd, 5);

    printf("Byte Stuffing Server waiting...\n");

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &len);

    recv(client_fd, data, sizeof(data), 0);

    /* Starting FLAG */
    stuffed[k++] = flag;

    /* Byte Stuffing */
    while (data[i] != '\0')
    {
        if (data[i] == flag || data[i] == esc)
        {
            stuffed[k++] = esc;
        }

        stuffed[k++] = data[i];

        i++;
    }

    /* Ending FLAG */
    stuffed[k++] = flag;

    stuffed[k] = '\0';

    /* Send complete frame at once */
    send(client_fd, stuffed, k + 1, 0);

    printf("Original Data : %s\n", data);
    printf("Stuffed Frame : %s\n", stuffed);

    close(client_fd);
    close(server_fd);

    return 0;
}
