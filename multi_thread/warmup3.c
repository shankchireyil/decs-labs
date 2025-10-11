/* round_robin_perthread.c
   Round-robin A->B->C using per-thread condition variables (no broadcast).
   Compile: gcc -pthread round_robin_perthread.c -o round_robin_perthread
   Run:     ./round_robin_perthread
*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 3
#define ITERATIONS 10

pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t conds[NUM_THREADS];
int turn = 0; /* which thread's turn it is (0..NUM_THREADS-1) */

void *worker(void *arg) 
{
    int id = *(int *)arg;
    for (int i = 0; i < ITERATIONS; ++i) {
        /* lock to check/modify shared state */
        pthread_mutex_lock(&mtx);

        /* wait until it's my turn */
        while (turn != id) {
            /* wait on my own cond var */
            pthread_cond_wait(&conds[id], &mtx);
        }

        /* do work */
        printf("Thread %d (iteration %d)\n", id, i+1);

        /* set next turn */
        turn = (turn + 1) % NUM_THREADS;

        /* signal exactly the next thread */
        pthread_cond_signal(&conds[turn]);

        pthread_mutex_unlock(&mtx);
    }
    return NULL;
}

int main(void) 
{
    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];

    /* init per-thread cond vars */
    for (int i = 0; i < NUM_THREADS; ++i)
        pthread_cond_init(&conds[i], NULL);

    /* start threads */
    for (int i = 0; i < NUM_THREADS; ++i) 
    {
        ids[i] = i;
        if (pthread_create(&threads[i], NULL, worker, &ids[i]) != 0) {
            perror("pthread_create");
            return EXIT_FAILURE;
        }
    }

    /* prime the pump: signal thread 0 to start (protected by mutex) */
    pthread_mutex_lock(&mtx);
    pthread_cond_signal(&conds[0]);
    pthread_mutex_unlock(&mtx);

    for (int i = 0; i < NUM_THREADS; ++i)
        pthread_join(threads[i], NULL);

    /* cleanup */
    for (int i = 0; i < NUM_THREADS; ++i)
        pthread_cond_destroy(&conds[i]);
    pthread_mutex_destroy(&mtx);

    printf("All threads done.\n");
    return 0;
}
