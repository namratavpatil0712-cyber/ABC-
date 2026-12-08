#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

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

    printf("%s", key);

    printf("\n");

    for (int i = 0; i < pos; i++)
        printf(" ");

    for (int i = 0; i < key_len; i++)
        printf("-");

    printf("\n");

    for (int i = 0; i < pos; i++)
        printf(" ");

    for (int i = 0; i < key_len; i++)
    {
        if (data[pos + i] == key[i])
            printf("0");
        else
            printf("1");
    }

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
            {
                if (data[i + j] == key[j])
                    data[i + j] = '0';
                else
                    data[i + j] = '1';
            }
        }
    }
}

int main()
{
    int server_sock;
    int client_sock;

    struct sockaddr_in server;
    struct sockaddr_in client;

    socklen_t client_len =
        sizeof(client);

    char transmitted[200];
    char key[100];
    char check_data[200];

    server_sock = socket(AF_INET,
                         SOCK_STREAM,
                         0);

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr =
        INADDR_ANY;

    bind(server_sock,
         (struct sockaddr *)&server,
         sizeof(server));

    listen(server_sock, 1);

    printf("Receiver waiting...\n");

    client_sock = accept(server_sock,
                         (struct sockaddr *)&client,
                         &client_len);

    recv(client_sock,
         transmitted,
         sizeof(transmitted),
         0);

    recv(client_sock,
         key,
         sizeof(key),
         0);

    printf("\n========== RECEIVER ==========\n");

    printf("\nReceived Data = %s",
           transmitted);

    printf("\nKey           = %s",
           key);

    strcpy(check_data, transmitted);

    printf("\n\nXOR Division:\n");

    crc_division(check_data, key);

    int data_len = strlen(transmitted);
    int key_len = strlen(key);

    printf("\nFinal Remainder = %s\n",
           check_data + data_len - key_len + 1);

    int error = 0;

    for (int i = data_len - key_len + 1;
         i < data_len;
         i++)
    {
        if (check_data[i] != '0')
        {
            error = 1;
            break;
        }
    }

    if (error == 0)
        printf("\nResult: NO ERROR DETECTED\n");
    else
        printf("\nResult: ERROR DETECTED\n");

    close(client_sock);
    close(server_sock);

    return 0;
}
