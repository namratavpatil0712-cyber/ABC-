#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int send_all(int sock, void *buffer, int size) {
    int total = 0;
    int n;

    while (total < size) {
        n = send(sock, (char *)buffer + total, size - total, 0);

        if (n <= 0)
            return -1;

        total += n;
    }

    return total;
}

int main() {
    int sock;
    struct sockaddr_in server;

    int m, r, n;
    char data[200];
    int h[201] = {0};

    printf("Enter number of data bits: ");
    scanf("%d", &m);

    printf("Enter data bits: ");
    scanf("%s", data);

    if ((int)strlen(data) != m) {
        printf("Enter exactly %d bits.\n", m);
        return 1;
    }

    printf("Enter number of parity bits: ");
    scanf("%d", &r);

    n = m + r;

    if ((1 << r) < n + 1) {
        printf("Not enough parity bits.\n");
        return 1;
    }

    int j = 0;

    for (int i = 1; i <= n; i++) {

        if ((i & (i - 1)) != 0) {
            h[i] = data[j] - '0';
            j++;
        }
    }

    for (int p = 1; p <= n; p *= 2) {

        int parity = 0;

        for (int i = 1; i <= n; i++) {

            if ((i & p) && i != p)
                parity ^= h[i];
        }

        h[p] = parity;
    }

    printf("\nPosition : ");

    for (int i = n; i >= 1; i--)
        printf("%2d ", i);

    printf("\nValue    : ");

    for (int i = n; i >= 1; i--)
        printf("%2d ", h[i]);

    printf("\nType     : ");

    for (int i = n; i >= 1; i--) {

        if ((i & (i - 1)) == 0) {
            printf("P%d  ", i);
        }
        else {
            int d = 1;

            for (int k = i + 1; k <= n; k++) {

                if ((k & (k - 1)) != 0)
                    d++;
            }

            printf("D%d  ", d);
        }
    }

    printf("\n");

    printf("\nParity Checks:\n");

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
        printf("             P%d = %d\n", p, h[p]);

        if (parity == 0)
            printf("             Even parity\n");
        else
            printf("             Odd parity\n");
    }

    printf("\nHamming Code: ");

    for (int i = n; i >= 1; i--)
        printf("%d", h[i]);

    printf("\n");

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        printf("Socket creation failed.\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        printf("Connection failed.\n");
        close(sock);
        return 1;
    }

    send_all(sock, &n, sizeof(n));
    send_all(sock, &r, sizeof(r));
    send_all(sock, h, sizeof(int) * (n + 1));

    printf("\nHamming code sent to receiver.\n");

    close(sock);

    return 0;
}
