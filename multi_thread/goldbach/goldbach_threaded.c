#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/time.h>
#include <fcntl.h>

#define maxN 100000
#define nW 20 

typedef struct
{
  int i;
  int j;
} thread_args;


bool primes[maxN+1];
int gb_count[maxN/2 + 1];


void *worker(void *args)
{

  thread_args *ptr = (thread_args *)args;

  for(int n = ptr->i; n <= ptr->j; n+=2) 
  {
    for(int p1 = 2; p1 <= n/2; p1++) 
    {
      int p2 = n - p1;
      if(primes[p1] && primes[p2]) 
      {
	      gb_count[n/2]++;
      }
    }
  }

}

void main(int argc, char *argv[]) 
{
  
  //Sieve of Eratosthenes
  for(int i =0; i <= maxN; i++) 
  {
    primes[i] = true;
  }

  for(int i =0; i <= maxN/2; i++) 
  {
    gb_count[i] = 0;
  }
  
  primes[0] = primes[1] = false;

  for(int p = 2; p <= sqrt(maxN); p++) 
  {
    if(primes[p]) 
    {
      for(int i = p*p; i <= maxN; i += p)
	      primes[i] = false;
    }
  }

  int prime_count = 0;
  for(int p = 2; p <= maxN; p++)
    if(primes[p]) 
    {
      prime_count++;
      //printf("Found prime %d\n", p);
    }
  printf("Computed primes upto %d, count = %d\n", maxN, prime_count);

  
  //Compute number of Goldbach pairs

  //start timer
  struct timeval tv_start, tv_end;
  gettimeofday(&tv_start, 0);

  //THE CALCULATIONS BELOW TO BE DONE IN PARALLEL

  pthread_t threads[nW];
  thread_args args[nW];
  int index_i = 4;
  int index_end = maxN; 

  for(int i=0;i<nW;i++)
  {

    args[i].i = index_i;
    args[i].j = (int)fmin( (float)maxN , (float)(index_i +(maxN)/nW ));

    if (pthread_create(&threads[i], NULL, worker, &args[i]) != 0) 
    {
        perror("pthread_create");
        return;
    }

    index_i = args[i].j + 1;
    if(index_i%2==1)
      index_i++;

  }


  for (int i = 0; i < nW; ++i)
      pthread_join(threads[i], NULL);


  // THREADS TO JOIN HERE, DO NOT CHANGE CODE BELOW
  
  //end timer and calculate elapsed time
  gettimeofday(&tv_end, 0);
  unsigned long elapsed_usec = ((tv_end.tv_sec * 1000000) + tv_end.tv_usec) - ((tv_start.tv_sec * 1000000) + tv_start.tv_usec);
  printf("elapsed time: %lu microseconds\n", elapsed_usec);

  //print values to file for checking correctness
  FILE *fptr = fopen("output_threaded.txt", "w");
  for(int i = 4; i <= maxN; i+=2)
    fprintf(fptr, "%d %d\n", i, gb_count[i/2]);
  fclose(fptr);
}
