/* threads_with_lock.c
   Multithreaded example WITH a mutex protecting the shared counter.
   Compile: gcc -pthread threads_with_lock.c -o threads_with_lock
   Run:     ./threads_with_lock
*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 10
#define INCREMENTS 1000

int counter = 0; /* shared global counter */
pthread_mutex_t counter_lock = PTHREAD_MUTEX_INITIALIZER; /* mutex to protect counter */

void *worker(void *arg) 
{
    (void)arg;
    for (int i = 0; i < INCREMENTS; ++i) {
        /* lock, update, unlock */
        pthread_mutex_lock(&counter_lock);
        ++counter;
        pthread_mutex_unlock(&counter_lock);
    }
    return NULL;
}

int main(void) 
{
    pthread_t threads[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; ++i) 
    {
        if (pthread_create(&threads[i], NULL, worker, NULL) != 0) 
        {
            perror("pthread_create");
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < NUM_THREADS; ++i) 
    {
        pthread_join(threads[i], NULL);
    }

    /* destroy the mutex (good practice) */
    pthread_mutex_destroy(&counter_lock);

    printf("Final counter = %d (expected %d)\n",
           counter, NUM_THREADS * INCREMENTS);

    return 0;
}
