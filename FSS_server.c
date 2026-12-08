#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_DATA 1100

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server, client;

    char received[MAX_DATA];
    char recovered[MAX_DATA];

    int frequency[8] = {
        200, 300, 400, 500,
        600, 700, 800, 900
    };

    int hop[8] = {3, 6, 1, 5, 2, 7, 4, 0};

    int i;
    int dataCount;
    int bitCount = 0;

    socklen_t client_len = sizeof(client);

   
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if(server_fd < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

   
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    
    if(bind(server_fd,
            (struct sockaddr *)&server,
            sizeof(server)) < 0)
    {
        printf("Bind failed\n");
        close(server_fd);
        return 1;
    }

    printf("Bind successful\n");

    
    listen(server_fd, 5);

    printf("Waiting for client...\n");

   
    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &client_len);

    if(client_fd < 0)
    {
        printf("Accept failed\n");
        close(server_fd);
        return 1;
    }

    printf("Client connected\n");

  
    memset(received, 0, sizeof(received));

    recv(client_fd,
         received,
         sizeof(received) - 1,
         0);

    dataCount = strlen(received);

    printf("\nReceived FHSS Data:\n");

    /*
       Each pair contains:
       Bit + Hop Index

       Example:
       13 06 21
       1 = bit
       3 = hop index
    */

    for(i = 0; i < dataCount; i = i + 2)
    {
        int bit;
        int hopIndex;

        bit = received[i] - '0';
        hopIndex = received[i + 1] - '0';

        printf("Bit = %d  Frequency = %d kHz\n",
               bit,
               frequency[hopIndex]);
    }

  

    for(i = 0; i < dataCount; i = i + 2)
    {
        int bit;
        int hopIndex;

        bit = received[i] - '0';
        hopIndex = received[i + 1] - '0';



        if(hopIndex == hop[bitCount % 8])
        {
            recovered[bitCount++] = bit + '0';
        }
    }

    recovered[bitCount] = '\0';

    printf("\nRecovered Data: %s\n", recovered);

    close(client_fd);
    close(server_fd);

    return 0;
}
