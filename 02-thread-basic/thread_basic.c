#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *print_message(void *arg)
{
    const char *message = arg;
    puts(message);
    return NULL;
}

int main(void)
{
    pthread_t worker;
    char message[] = "[child] hello";

    puts("[parent] before create");

    int rc = pthread_create(&worker, NULL, print_message, message);
    if (rc != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(rc));
        return EXIT_FAILURE;
    }

    rc = pthread_join(worker, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_join: %s\n", strerror(rc));
        return EXIT_FAILURE;
    }

    puts("[parent] after join");
    return EXIT_SUCCESS;
}
