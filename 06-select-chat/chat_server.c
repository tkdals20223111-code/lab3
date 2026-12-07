#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

enum { MAX_LINE = 512, PORT = 9001 };

struct input {
    char line[MAX_LINE];
    size_t used;
};

static struct input inputs[FD_SETSIZE];

static void fail(const char *operation)
{
    perror(operation);
    exit(EXIT_FAILURE);
}

static void disconnect(fd_set *active, int fd)
{
    FD_CLR(fd, active);
    close(fd);
    inputs[fd].used = 0;
    printf("[server] disconnected fd=%d\n", fd);
}

static void broadcast(fd_set *active, int listener, int sender,
                      const char *line, size_t length)
{
    for (int fd = 0; fd < FD_SETSIZE; ++fd) {
        if (fd == listener || fd == sender || !FD_ISSET(fd, active))
            continue;

        size_t sent = 0;
        while (sent < length) {
            ssize_t n = send(fd, line + sent, length - sent,
                             MSG_NOSIGNAL | MSG_DONTWAIT);
            if (n < 0 && errno == EINTR)
                continue;
            if (n <= 0) {
                disconnect(active, fd);
                break;
            }
            sent += (size_t)n;
        }
    }
}

static void receive_lines(fd_set *active, int listener, int fd)
{
    char chunk[256];
    ssize_t n = recv(fd, chunk, sizeof chunk, 0);
    if (n < 0 && errno == EINTR)
        return;
    if (n <= 0) {
        disconnect(active, fd);
        return;
    }

    struct input *input = &inputs[fd];
    for (ssize_t i = 0; i < n; ++i) {
        if (input->used == sizeof input->line) {
            disconnect(active, fd);
            return;
        }

        input->line[input->used++] = chunk[i];
        if (chunk[i] == '\n') {
            printf("[server] message from fd=%d (%zu bytes)\n",
                   fd, input->used);
            broadcast(active, listener, fd, input->line, input->used);
            input->used = 0;
        }
    }
}

int main(void)
{
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0)
        fail("socket");
    if (listener >= FD_SETSIZE) {
        fprintf(stderr, "listener fd exceeds select limit\n");
        return EXIT_FAILURE;
    }

    int reuse = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse) < 0)
        fail("setsockopt");

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };
    if (bind(listener, (struct sockaddr *)&address, sizeof address) < 0)
        fail("bind");
    if (listen(listener, 16) < 0)
        fail("listen");

    fd_set active;
    FD_ZERO(&active);
    FD_SET(listener, &active);
    puts("[server] listening on 127.0.0.1:9001");
    fflush(stdout);

    for (;;) {
        fd_set ready = active;
        if (select(FD_SETSIZE, &ready, NULL, NULL, NULL) < 0) {
            if (errno == EINTR)
                continue;
            fail("select");
        }

        if (FD_ISSET(listener, &ready)) {
            int fd = accept(listener, NULL, NULL);
            if (fd >= FD_SETSIZE) {
                close(fd);
            } else if (fd >= 0) {
                FD_SET(fd, &active);
                printf("[server] connected fd=%d\n", fd);
            } else if (errno != EINTR) {
                perror("accept");
            }
        }

        for (int fd = 0; fd < FD_SETSIZE; ++fd) {
            if (fd != listener && FD_ISSET(fd, &ready) && FD_ISSET(fd, &active))
                receive_lines(&active, listener, fd);
        }
    }
}
