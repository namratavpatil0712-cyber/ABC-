#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int recv_all(int sock, void *buffer, int size) {
    int total = 0;
    int n;

    while (total < size) {
        n = recv(sock, (char *)buffer + total, size - total, 0);

        if (n <= 0)
            return -1;

        total += n;
    }

    return total;
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server, client;

    int n, r;
    int h[201] = {0};

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));
    listen(server_fd, 5);

    printf("Waiting for transmitter...\n");

    socklen_t len = sizeof(client);

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &len);

    if (client_fd < 0) {
        printf("Accept failed.\n");
        return 1;
    }

    if (recv_all(client_fd, &n, sizeof(n)) < 0) {
        printf("Failed to receive n.\n");
        return 1;
    }

    if (recv_all(client_fd, &r, sizeof(r)) < 0) {
        printf("Failed to receive r.\n");
        return 1;
    }

    if (recv_all(client_fd, h, sizeof(int) * (n + 1)) < 0) {
        printf("Failed to receive Hamming code.\n");
        return 1;
    }

    printf("\nReceived Hamming Code: ");

    for (int i = n; i >= 1; i--)
        printf("%d", h[i]);

    printf("\n");

    printf("\nParity Checks:\n");

    int error = 0;

    for (int p = 1; p <= n; p *= 2) {

        int parity = 0;

        printf("\nP%d check -> ", p);

        for (int i = 1; i <= n; i++) {
            if (i & p)
                printf("%d ", i);
        }

        printf("\n             ");

        for (int i = 1; i <= n; i++) {
            if (i & p) {
                printf("%d ", h[i]);
                parity ^= h[i];
            }
        }

        printf("\n");
        printf("             P%d check = %d\n", p, parity);

        if (parity)
            error += p;
    }

    if (error == 0) {
        printf("\nNo error detected.\n");
    }
    else {
        printf("\nError detected at position: %d\n", error);

        h[error] ^= 1;

        printf("Corrected Hamming Code: ");

        for (int i = n; i >= 1; i--)
            printf("%d", h[i]);

        printf("\n");
    }

    printf("\nOriginal Data: ");

    for (int i = n; i >= 1; i--) {
        if ((i & (i - 1)) != 0)
            printf("%d", h[i]);
    }

    printf("\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
