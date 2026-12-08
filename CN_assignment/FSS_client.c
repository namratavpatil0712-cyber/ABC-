#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_DATA 1100

int main()
{
    int client_fd;
    struct sockaddr_in server;

    char data[MAX_DATA];
    char signal[MAX_DATA];

    int frequency[8] = {
        200, 300, 400, 500,
        600, 700, 800, 900
    };

    int hop[8] = {3, 6, 1, 5, 2, 7, 4, 0};

    int i;
    int dataCount;

   
    client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if(client_fd < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

    
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    
    if(connect(client_fd,
               (struct sockaddr *)&server,
               sizeof(server)) < 0)
    {
        printf("Connection failed\n");
        close(client_fd);
        return 1;
    }

    printf("Connected to server\n");

    
    printf("\nEnter binary data: ");
    scanf("%s", data);

    dataCount = strlen(data);

    printf("\nFHSS Transmission:\n");


    for(i = 0; i < dataCount; i++)
    {
        int hopIndex;
        int freq;

        hopIndex = hop[i % 8];

        freq = frequency[hopIndex];

        printf("Bit = %c  Hop = %d  Frequency = %d kHz\n",
               data[i],
               hopIndex,
               freq);

     

        signal[i * 2] = data[i];

        signal[i * 2 + 1] = hopIndex + '0';
    }

    signal[dataCount * 2] = '\0';

   

    send(client_fd,
         signal,
         strlen(signal),
         0);

    printf("\nFHSS data sent successfully\n");

    close(client_fd);

    return 0;
}
