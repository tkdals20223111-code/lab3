#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PORT = 8080, MAX_BODY = 4096, MAX_HEADERS = 32 };

struct request {
    char method[16];
    char target[256];
    char content_type[256];
    size_t length;
    bool has_length;
    char body[MAX_BODY];
};

static void print_response(int peer, const char *status, const char *body)
{
    dprintf(peer, "HTTP/1.1 %s\r\n"
                  "Content-Type: text/plain; charset=utf-8\r\n"
                  "Content-Length: %zu\r\n"
                  "Connection: close\r\n\r\n%s",
            status, strlen(body), body);
}

/* Read a bounded HTTP line and remove its CRLF ending. */
static bool read_line(FILE *input, char *line, size_t capacity)
{
    size_t used = 0;
    for (;;) {
        int byte = fgetc(input);
        if (byte == EOF || byte == '\0' || used == capacity - 1)
            return false;
        if (byte == '\n') {
            if (used == 0 || line[used - 1] != '\r')
                return false;
            line[used - 1] = '\0';
            return true;
        }
        line[used++] = (char)byte;
    }
}

static bool read_headers(FILE *input, struct request *request)
{
    char line[1024];
    for (int i = 0; i < MAX_HEADERS; ++i) {
        if (!read_line(input, line, sizeof line))
            return false;
        if (line[0] == '\0')
            return true;

        char *value = strchr(line, ':');
        if (value == NULL || value == line)
            return false;
        *value++ = '\0';
        value += strspn(value, " \t");
        size_t size = strlen(value);
        while (size > 0 && (value[size - 1] == ' ' || value[size - 1] == '\t'))
            value[--size] = '\0';

        if (strcasecmp(line, "Transfer-Encoding") == 0)
            return false;
        if (strcasecmp(line, "Content-Length") == 0) {
            if (request->has_length || size == 0 ||
                strspn(value, "0123456789") != size)
                return false;
            unsigned long length = strtoul(value, NULL, 10);
            if (length > MAX_BODY)
                return false;
            request->length = (size_t)length;
            request->has_length = true;
        }
        if (strcasecmp(line, "Content-Type") == 0) {
            if (size >= sizeof request->content_type)
                return false;
            memcpy(request->content_type, value, size + 1);
        }
    }
    return false;
}

static bool send_bytes(int peer, const char *buffer, size_t length)
{
    while (length > 0) {
        ssize_t sent = send(peer, buffer, length, MSG_NOSIGNAL);
        if (sent < 0 && errno == EINTR)
            continue;
        if (sent <= 0)
            return false;
        buffer += sent;
        length -= (size_t)sent;
    }
    return true;
}

static void run_cgi(int peer, int listener, const struct request *request,
                    const char *query)
{
    FILE *body = tmpfile();
    FILE *result = tmpfile();
    if (body == NULL || result == NULL ||
        fwrite(request->body, 1, request->length, body) != request->length ||
        fseek(body, 0, SEEK_SET) != 0) {
        print_response(peer, "500 Internal Server Error", "CGI input setup failed\n");
        goto cleanup;
    }

    char length[32];
    snprintf(length, sizeof length, "%zu", request->length);
    pid_t child = fork();
    if (child == 0) {
        if (dup2(fileno(body), STDIN_FILENO) == -1 ||
            dup2(fileno(result), STDOUT_FILENO) == -1 ||
            setenv("REQUEST_METHOD", request->method, 1) == -1 ||
            setenv("QUERY_STRING", query, 1) == -1 ||
            setenv("CONTENT_LENGTH", length, 1) == -1 ||
            setenv("CONTENT_TYPE", request->content_type, 1) == -1)
            _exit(126);

        close(peer);
        close(listener);
        close(fileno(body));
        close(fileno(result));
        execl("/bin/sh", "sh", "./echo.cgi", (char *)NULL);
        _exit(127);
    }

    int status;
    pid_t waited = -1;
    if (child > 0) {
        do {
            waited = waitpid(child, &status, 0);
        } while (waited == -1 && errno == EINTR);
    }
    if (child < 0 || waited != child || !WIFEXITED(status) ||
        WEXITSTATUS(status) != 0 || fseek(result, 0, SEEK_SET) != 0) {
        print_response(peer, "500 Internal Server Error", "CGI execution failed\n");
        goto cleanup;
    }

    const char prefix[] = "HTTP/1.1 200 OK\r\nConnection: close\r\n";
    if (send_bytes(peer, prefix, sizeof prefix - 1)) {
        char buffer[1024];
        size_t n;
        while ((n = fread(buffer, 1, sizeof buffer, result)) != 0) {
            if (!send_bytes(peer, buffer, n))
                break;
        }
    }

cleanup:
    if (body != NULL)
        fclose(body);
    if (result != NULL)
        fclose(result);
}

static void handle_request(FILE *input, int peer, int listener)
{
    struct request request = {0};
    char line[1024], version[16], extra;
    if (!read_line(input, line, sizeof line) ||
        sscanf(line, "%15s %255s %15s %c", request.method, request.target,
               version, &extra) != 3 ||
        (strcmp(version, "HTTP/1.1") != 0 && strcmp(version, "HTTP/1.0") != 0) ||
        request.target[0] != '/' || !read_headers(input, &request)) {
        print_response(peer, "400 Bad Request", "Invalid HTTP request\n");
        return;
    }

    bool is_get = strcmp(request.method, "GET") == 0;
    bool is_post = strcmp(request.method, "POST") == 0;
    if (!is_get && !is_post) {
        print_response(peer, "501 Not Implemented", "Use GET or POST\n");
        return;
    }
    if (is_post && !request.has_length) {
        print_response(peer, "411 Length Required", "Content-Length required\n");
        return;
    }
    if (fread(request.body, 1, request.length, input) != request.length) {
        print_response(peer, "400 Bad Request", "Incomplete request body\n");
        return;
    }

    char *query = strchr(request.target, '?');
    if (query != NULL)
        *query++ = '\0';

    if (is_get && strcmp(request.target, "/") == 0) {
        print_response(peer, "200 OK", "Hello from LAB3 HTTP server\n");
    } else if (strcmp(request.target, "/cgi-bin/echo") == 0) {
        run_cgi(peer, listener, &request, query == NULL ? "" : query);
    } else {
        print_response(peer, "404 Not Found", "Route not found\n");
    }
}

static void fail(const char *operation)
{
    perror(operation);
    exit(EXIT_FAILURE);
}

int main(void)
{
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)
        fail("signal");

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == -1)
        fail("socket");

    int reuse = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse) == -1)
        fail("setsockopt");

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };
    if (bind(listener, (struct sockaddr *)&address, sizeof address) == -1)
        fail("bind");
    if (listen(listener, 8) == -1)
        fail("listen");

    puts("[server] http://127.0.0.1:8080");
    fflush(stdout);

    for (;;) {
        int peer = accept(listener, NULL, NULL);
        if (peer == -1) {
            if (errno == EINTR)
                continue;
            fail("accept");
        }

        const struct timeval timeout = { .tv_sec = 5 };
        if (setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout) == -1 ||
            setsockopt(peer, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout) == -1) {
            perror("socket timeout");
            close(peer);
            continue;
        }

        FILE *input = fdopen(peer, "r");
        if (input == NULL) {
            perror("fdopen");
            close(peer);
            continue;
        }

        handle_request(input, peer, listener);
        fclose(input);
    }
}
