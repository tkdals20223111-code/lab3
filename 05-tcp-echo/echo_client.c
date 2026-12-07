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
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == -1)
        fail("socket");

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(9000),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };

    if (connect(server, (struct sockaddr *)&address, sizeof address) == -1)
        fail("connect");

    const char message[] = "hello TCP\n";
    size_t length = sizeof message - 1;
    for (size_t sent = 0; sent < length;) {
        ssize_t n = send(server, message + sent, length - sent, MSG_NOSIGNAL);
        if (n == -1 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (n == 0)
                errno = EIO;
            fail("send");
        }
        sent += (size_t)n;
    }
    printf("[client] sent: %s", message);

    if (shutdown(server, SHUT_WR) == -1)
        fail("shutdown");

    fputs("[client] echo: ", stdout);
    char buffer[256];
    for (;;) {
        ssize_t received = recv(server, buffer, sizeof buffer, 0);
        if (received == 0)
            break;
        if (received == -1) {
            if (errno == EINTR)
                continue;
            fail("recv");
        }
        fwrite(buffer, 1, (size_t)received, stdout);
    }

    close(server);
    return EXIT_SUCCESS;
}
