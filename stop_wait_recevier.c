#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int server_sock, client_sock;
    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);

    int packet;

    
    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

   
    bind(server_sock,
         (struct sockaddr *)&server,
         sizeof(server));

   
    listen(server_sock, 5);

    printf("Server waiting...\n");

   
    client_sock = accept(server_sock,
                         (struct sockaddr *)&client,
                         &client_len);

    printf("Client connected.\n\n");

   
    while (1)
    {
        int received = recv(client_sock,
                            &packet,
                            sizeof(packet),
                            0);

        if (received <= 0)
            break;

        printf("Server: Packet %d received\n", packet);

       
        send(client_sock,
             &packet,
             sizeof(packet),
             0);

        printf("Server: ACK %d sent\n\n", packet);
    }

    close(client_sock);
    close(server_sock);

    return 0;
}
