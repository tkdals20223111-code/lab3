#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { CHILD = 0, PARENT = 1, REPEATS = 3 };

static int turn = CHILD;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;

static void check(int rc, const char *operation)
{
    if (rc != 0) {
        fprintf(stderr, "%s: %s\n", operation, strerror(rc));
        exit(EXIT_FAILURE);
    }
}

static void print_turn(int mine, const char *message)
{
    for (int i = 0; i < REPEATS; ++i) {
        check(pthread_mutex_lock(&lock), "mutex lock");
        while (turn != mine)
            check(pthread_cond_wait(&changed, &lock), "cond wait");
        check(pthread_mutex_unlock(&lock), "mutex unlock");

        struct timespec remaining = { .tv_sec = 1 };
        while (nanosleep(&remaining, &remaining) == -1) {
            if (errno != EINTR) {
                perror("nanosleep");
                exit(EXIT_FAILURE);
            }
        }

        check(pthread_mutex_lock(&lock), "mutex lock");
        puts(message);
        fflush(stdout);
        turn = 1 - mine;
        check(pthread_cond_signal(&changed), "cond signal");
        check(pthread_mutex_unlock(&lock), "mutex unlock");
    }
}

static void *child_main(void *arg)
{
    (void)arg;
    print_turn(CHILD, "hello child");
    return NULL;
}

int main(void)
{
    pthread_t child;

    check(pthread_create(&child, NULL, child_main, NULL), "create child");
    print_turn(PARENT, "hello parent");
    check(pthread_join(child, NULL), "join child");

    check(pthread_cond_destroy(&changed), "destroy cond");
    check(pthread_mutex_destroy(&lock), "destroy mutex");
    return EXIT_SUCCESS;
}
