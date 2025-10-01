/* threads_with_lock.c
   Multithreaded example WITH a mutex protecting the shared counter.
   Compile: gcc -pthread threads_with_lock.c -o threads_with_lock
   Run:     ./threads_with_lock
*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 100

void *worker(void *arg) 
{
    int *i = (int *)arg;
    printf("I'm working thread %d\n",*i);
    return NULL;
}

int main(void) 
{
    pthread_t threads[NUM_THREADS];
    int thread_args[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; ++i) 
    {   
        thread_args[i] = i;
        if (pthread_create(&threads[i], NULL, worker, &thread_args[i]) != 0) 
        {
            perror("pthread_create");
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < NUM_THREADS; ++i) 
    {
        pthread_join(threads[i], NULL);
    }


    printf("I'm the main thread\n");

    return 0;
}
