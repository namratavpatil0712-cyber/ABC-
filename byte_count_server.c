#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int server_sock, client_sock;

    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);

    char data[1000];
    char result[3000];

    int frame_no = 1;
    int position = 0;
    int count;
    int i;


    server_sock = socket(AF_INET, SOCK_STREAM, 0);


    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;


    bind(server_sock,
         (struct sockaddr*)&server,
         sizeof(server));


    listen(server_sock, 5);

    printf("Server waiting...\n");


    client_sock = accept(
        server_sock,
        (struct sockaddr*)&client,
        &client_len
    );


    memset(data, 0, sizeof(data));

    int received = recv(
        client_sock,
        data,
        sizeof(data) - 1,
        0
    );

    data[received] = '\0';

    printf("\nComplete Byte Stream:\n");
    printf("%s\n\n", data);

    strcpy(result, "");


    while (data[position] != '\0')
    {

        while (data[position] == ' ')
            position++;

        if (data[position] == '\0')
            break;


        char number[20];
        int k = 0;

        while (data[position] != ' ' &&
               data[position] != '\0')
        {
            number[k++] = data[position++];
        }

        number[k] = '\0';

        count = atoi(number);

        if (count <= 0)
        {
            printf("Invalid byte count.\n");
            break;
        }

        printf("Frame %d: %d ", frame_no, count);

        sprintf(
            result + strlen(result),
            "Frame %d: %d ",
            frame_no,
            count
        );


        for (i = 0; i < count - 1; i++)
        {
            /* Skip spaces */
            while (data[position] == ' ')
                position++;

            if (data[position] == '\0')
            {
                printf("\nIncomplete Frame.\n");
                close(client_sock);
                close(server_sock);
                return 0;
            }


            char byte[20];
            int b = 0;

            while (data[position] != ' ' &&
                   data[position] != '\0')
            {
                byte[b++] = data[position++];
            }

            byte[b] = '\0';

            printf("%s ", byte);

            strcat(result, byte);
            strcat(result, " ");
        }

        printf("\n");

        strcat(result, "\n");

        frame_no++;
    }


    send(
        client_sock,
        result,
        strlen(result),
        0
    );

    close(client_sock);
    close(server_sock);

    return 0;
}
