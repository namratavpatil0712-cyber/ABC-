
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080

void print_xor(char *data, char *key, int pos)
{
    int key_len = strlen(key);

    printf("\n");

    for (int i = 0; i < pos; i++)
        printf(" ");

    for (int i = pos; i < pos + key_len; i++)
        printf("%c", data[i]);

    printf("\n");

    for (int i = 0; i < pos; i++)
        printf(" ");

    printf("%s\n", key);

    for (int i = 0; i < pos; i++)
        printf(" ");

    for (int i = 0; i < key_len; i++)
        printf("-");

    printf("\n");

    for (int i = 0; i < pos; i++)
        printf(" ");

    for (int i = 0; i < key_len; i++)
        printf("%c", data[pos + i] == key[i] ? '0' : '1');

    printf("\n");
}

void crc_division(char *data, char *key)
{
    int data_len = strlen(data);
    int key_len = strlen(key);

    for (int i = 0; i <= data_len - key_len; i++)
    {
        if (data[i] == '1')
        {
            print_xor(data, key, i);

            for (int j = 0; j < key_len; j++)
                data[i + j] = (data[i + j] == key[j]) ? '0' : '1';
        }
    }
}

int receive_all(int sock, void *buffer, int length)
{
    int total = 0;
    while (total < length)
    {
        int n = recv(sock, (char *)buffer + total, length - total, 0);
        if (n <= 0)
            return -1;
        total += n;
    }
    return total;
}

int main()
{
    int server_sock, client_sock;

    struct sockaddr_in server, client;

    socklen_t client_len = sizeof(client);

    char transmitted[1800];
    char key[100];
    char check_data[1800];

    int lengths[2];

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Binding failed");
        close(server_sock);
        return 1;
    }

    listen(server_sock, 1);

    printf("Receiver waiting...\n");

    client_sock = accept(server_sock, (struct sockaddr *)&client, &client_len);

    if (client_sock < 0)
    {
        perror("Accept failed");
        close(server_sock);
        return 1;
    }

    if (receive_all(client_sock, lengths, sizeof(lengths)) < 0)
        return 1;

    int transmitted_len = ntohl(lengths[0]);
    int key_len = ntohl(lengths[1]);

    if (transmitted_len <= 0 || transmitted_len >= sizeof(transmitted) ||
        key_len < 2 || key_len >= sizeof(key))
        return 1;

    if (receive_all(client_sock, transmitted, transmitted_len) < 0 ||
        receive_all(client_sock, key, key_len) < 0)
        return 1;

    transmitted[transmitted_len] = '\0';
    key[key_len] = '\0';

    close(client_sock);

    printf("\n========== RECEIVER ==========\n");

    printf("\nReceived Data = %s\n", transmitted);
    printf("\nCRC Key = %s\n", key);

    strcpy(check_data, transmitted);

    printf("\nXOR Division:\n");

    crc_division(check_data, key);

    int error = 0;

    printf("\nFinal Remainder = %s\n",
           check_data + transmitted_len - key_len + 1);

    for (int i = transmitted_len - key_len + 1; i < transmitted_len; i++)
    {
        if (check_data[i] != '0')
        {
            error = 1;
            break;
        }
    }

    if (error == 0)
    {
        printf("\nResult: NO ERROR DETECTED\n");
        printf("Data received correctly.\n");
    }
    else
    {
        printf("\nResult: ERROR DETECTED\n");
    }

    close(server_sock);

    return 0;
}
