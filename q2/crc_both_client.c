
#include <stdio.h>
#include <stdlib.h>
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

int main()
{
    int sock;
    struct sockaddr_in server;

    char input[100];
    char data[1600];
    char key[100];
    char new_data[1800];
    char remainder[100];
    char transmitted[1800];

    printf("Enter message: ");
    scanf("%99s", input);

    printf("Enter CRC key: ");
    scanf("%99s", key);

    int key_len = strlen(key);

    if (key_len < 2)
        return 1;

    for (int i = 0; i < key_len; i++)
        if (key[i] != '0' && key[i] != '1')
            return 1;

    if (key[0] != '1')
        return 1;

    data[0] = '\0';

    for (int i = 0; input[i] != '\0'; i++)
    {
        unsigned char ch = input[i];

        for (int j = 15; j >= 0; j--)
        {
            char bit = (ch & (1 << (j % 8))) ? '1' : '0';
            int byte_index = j / 8;
            if (byte_index == 0)
            {
                char temp[9];
                for (int k = 0; k < 8; k++)
                    temp[k] = (ch & (1 << (7 - k))) ? '1' : '0';
                temp[8] = '\0';
                strcat(data, temp);
                break;
            }
        }
    }

    int data_len = strlen(data);

    strcpy(new_data, data);

    for (int i = 0; i < key_len - 1; i++)
        strcat(new_data, "0");

    printf("\n========== TRANSMITTER ==========\n");

    printf("\n16-bit ASCII Data = %s\n", data);
    printf("\nCRC Key = %s\n", key);
    printf("\nNew Data = %s\n", new_data);

    printf("\nXOR Division:\n");

    crc_division(new_data, key);

    strcpy(remainder, new_data + data_len);

    printf("\nCRC Remainder = %s\n", remainder);

    strcpy(transmitted, data);
    strcat(transmitted, remainder);

    printf("\nTransmitted Data = %s\n", transmitted);

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    int transmitted_len = strlen(transmitted);
    int key_length = strlen(key);

    int lengths[2] = {htonl(transmitted_len), htonl(key_length)};

    if (send(sock, lengths, sizeof(lengths), 0) != sizeof(lengths) ||
        send(sock, transmitted, transmitted_len, 0) != transmitted_len ||
        send(sock, key, key_length, 0) != key_length)
    {
        perror("Send failed");
        close(sock);
        return 1;
    }

    close(sock);

    return 0;
}
