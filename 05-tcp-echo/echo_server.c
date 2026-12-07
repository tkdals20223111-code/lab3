#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

static void fail(const char *operation)
{
    perror(operation);
    exit(EXIT_FAILURE);
}

int main(void)
{
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == -1)
        fail("socket");

    int reuse = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse) == -1)
        fail("setsockopt");

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(9000),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };

    if (bind(listener, (struct sockaddr *)&address, sizeof address) == -1)
        fail("bind");
    if (listen(listener, 1) == -1)
        fail("listen");

    puts("[server] listening on 127.0.0.1:9000");
    fflush(stdout);

    int peer = accept(listener, NULL, NULL);
    if (peer == -1)
        fail("accept");

    char buffer[256];
    for (;;) {
        ssize_t received = recv(peer, buffer, sizeof buffer, 0);
        if (received == 0)
            break;
        if (received == -1) {
            if (errno == EINTR)
                continue;
            fail("recv");
        }

        for (ssize_t sent = 0; sent < received;) {
            ssize_t n = send(peer, buffer + sent,
                             (size_t)(received - sent), MSG_NOSIGNAL);
            if (n == -1 && errno == EINTR)
                continue;
            if (n <= 0) {
                if (n == 0)
                    errno = EIO;
                fail("send");
            }
            sent += n;
        }
        printf("[server] echoed %zd bytes\n", received);
    }

    close(peer);
    close(listener);
    puts("[server] connection closed");
    return EXIT_SUCCESS;
}
