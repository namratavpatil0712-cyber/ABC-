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
    int sock;
    struct sockaddr_in server;

    char data[100];
    char key[100];
    char new_data[200];
    char remainder[100];
    char transmitted[200];

    printf("Enter data: ");
    scanf("%s", data);

    printf("Enter key: ");
    scanf("%s", key);

    int data_len = strlen(data);
    int key_len = strlen(key);

    strcpy(new_data, data);

    for (int i = 0; i < key_len - 1; i++)
        strcat(new_data, "0");

    printf("\n========== TRANSMITTER ==========\n");

    printf("\nData       : %s", data);
    printf("\nKey        : %s", key);
    printf("\nn          : %d", key_len);
    printf("\nn - 1      : %d", key_len - 1);

    printf("\nNew Data   : %s\n", new_data);

    printf("\nXOR Division:\n");

    crc_division(new_data, key);

    strcpy(remainder, new_data + data_len);

    printf("\nCRC Remainder = %s\n", remainder);

    strcpy(transmitted, data);
    strcat(transmitted, remainder);

    printf("\nTransmitted Data = %s\n",
           transmitted);

    sock = socket(AF_INET,
                  SOCK_STREAM,
                  0);

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    connect(sock,
            (struct sockaddr *)&server,
            sizeof(server));

    send(sock,
         transmitted,
         sizeof(transmitted),
         0);

    send(sock,
         key,
         sizeof(key),
         0);

    close(sock);

    return 0;
}
