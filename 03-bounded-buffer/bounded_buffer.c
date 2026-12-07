#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CAPACITY = 2, WORKERS = 2, ITEMS_PER_PRODUCER = 4 };

static int buffer[CAPACITY];
static int head, tail, count, done;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
static pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;

static void check(int rc, const char *operation)
{
    if (rc != 0) {
        fprintf(stderr, "%s: %s\n", operation, strerror(rc));
        exit(EXIT_FAILURE);
    }
}

static void *produce(void *arg)
{
    int id = *(const int *)arg;

    for (int i = 1; i <= ITEMS_PER_PRODUCER; ++i) {
        int item = id * 100 + i;

        check(pthread_mutex_lock(&lock), "mutex lock");
        while (count == CAPACITY)
            check(pthread_cond_wait(&not_full, &lock), "wait not_full");

        buffer[tail] = item;
        tail = (tail + 1) % CAPACITY;
        ++count;
        printf("P%d put %d (count=%d)\n", id, item, count);

        check(pthread_cond_signal(&not_empty), "signal not_empty");
        check(pthread_mutex_unlock(&lock), "mutex unlock");
    }
    return NULL;
}

static void *consume(void *arg)
{
    int id = *(const int *)arg;

    for (;;) {
        check(pthread_mutex_lock(&lock), "mutex lock");
        while (count == 0 && !done)
            check(pthread_cond_wait(&not_empty, &lock), "wait not_empty");

        if (count == 0 && done) {
            check(pthread_mutex_unlock(&lock), "mutex unlock");
            break;
        }

        int item = buffer[head];
        head = (head + 1) % CAPACITY;
        --count;
        printf("C%d got %d (count=%d)\n", id, item, count);

        check(pthread_cond_signal(&not_full), "signal not_full");
        check(pthread_mutex_unlock(&lock), "mutex unlock");
    }
    return NULL;
}

int main(void)
{
    pthread_t producers[WORKERS], consumers[WORKERS];
    int ids[WORKERS] = {1, 2};

    for (int i = 0; i < WORKERS; ++i) {
        check(pthread_create(&producers[i], NULL, produce, &ids[i]),
              "create producer");
        check(pthread_create(&consumers[i], NULL, consume, &ids[i]),
              "create consumer");
    }

    for (int i = 0; i < WORKERS; ++i)
        check(pthread_join(producers[i], NULL), "join producer");

    check(pthread_mutex_lock(&lock), "mutex lock");
    done = 1;
    check(pthread_cond_broadcast(&not_empty), "broadcast not_empty");
    check(pthread_mutex_unlock(&lock), "mutex unlock");

    for (int i = 0; i < WORKERS; ++i)
        check(pthread_join(consumers[i], NULL), "join consumer");

    printf("finished (count=%d)\n", count);

    check(pthread_cond_destroy(&not_full), "destroy not_full");
    check(pthread_cond_destroy(&not_empty), "destroy not_empty");
    check(pthread_mutex_destroy(&lock), "destroy mutex");
    return EXIT_SUCCESS;
}
