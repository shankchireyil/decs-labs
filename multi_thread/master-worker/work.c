#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <wait.h>
#include <pthread.h>

int item_to_produce, curr_buff_size,item_consumed;
int total_items, max_buf_size, num_workers, num_masters;
int *buffer;

pthread_mutex_t buffer_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t buffer_not_empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t buffer_not_filled = PTHREAD_COND_INITIALIZER;


void master_message(int mid,  int item)
{
    printf("master %d : produced %d\n",mid,item);
}

void worker_message(int wid,  int item)
{
    printf("worker %d : consumed %d\n",wid,item);
}


void* buffer_loader(void* args)
{

    //id = master thread id
    int id = *(int *)args;

    while(1)
    {

        pthread_mutex_lock(&buffer_lock);
    
        while(curr_buff_size == max_buf_size)
        {
            pthread_cond_wait(&buffer_not_empty,&buffer_lock);
        }

        if(item_to_produce > total_items)
        {
            pthread_mutex_unlock(&buffer_lock);
            break;
        }

        buffer[curr_buff_size] = item_to_produce;
        master_message(id, item_to_produce);
        curr_buff_size++;
        item_to_produce++;

        pthread_cond_broadcast(&buffer_not_filled);
        pthread_mutex_unlock(&buffer_lock);

    }

    return NULL;
}


void* buffer_consumer(void* args)
{

    int id = *(int *)args;

    while(1)
    {
        pthread_mutex_lock(&buffer_lock);
        
        if(item_consumed == total_items)
        {
            pthread_mutex_unlock(&buffer_lock);
            return NULL;
        }
        
        while((curr_buff_size == 0) && (item_consumed != total_items))
        {
            pthread_cond_wait(&buffer_not_filled,&buffer_lock);
        }

        if(item_consumed == total_items)
        {
            pthread_mutex_unlock(&buffer_lock);
            return NULL;
        }

        item_consumed = buffer[0];
        worker_message(id,item_consumed);
        for(int i = 1;i<curr_buff_size;i++)
        {
            buffer[i-1] = buffer[i];
        }

        curr_buff_size--;

        pthread_cond_broadcast(&buffer_not_empty);
        pthread_mutex_unlock(&buffer_lock);

    }

}

int main(int argc, char *argv[])
{


    if (argc < 5) 
    {
        printf("./master-worker #total_items #max_buf_size #num_workers #masters e.g. ./exe 10000 1000 4 3\n");
        exit(1);
    }
    else 
    {
        num_masters = atoi(argv[4]);
        num_workers = atoi(argv[3]);
        total_items = atoi(argv[1]);
        max_buf_size = atoi(argv[2]);
    }


    //creating master and worker threads
    pthread_t *master,*worker;
    master = (pthread_t *)malloc(sizeof(pthread_t)*num_masters);
    worker = (pthread_t *)malloc(sizeof(pthread_t)*num_workers);


    //creating thread ids
    int *mid,*wid;
    mid = (int *)malloc(sizeof(int)*num_masters);
    wid = (int *)malloc(sizeof(int)*num_workers);

    //create buffer
    buffer = (int *)malloc(sizeof(int)*max_buf_size);
    memset(buffer,0,max_buf_size*sizeof(int));

    //create jobs

    //1. create master jobs
    for(int i=0;i<num_masters;i++)
    {
        mid[i] = i;
        pthread_create(&master[i],NULL,buffer_loader, &mid[i]);
    }

    //2. create worker jobs
    for(int i=0;i<num_workers;i++)
    {
        wid[i] = i;
        pthread_create(&worker[i],NULL,buffer_consumer, &wid[i]);
    }

    //waiting for job completion

    for(int i = 0;i<num_masters;i++)
    {
        pthread_join(master[i],NULL);
    }

    for(int i = 0;i<num_workers;i++)
    {
        pthread_join(worker[i],NULL);
    }

    free(worker);
    free(master);
    free(mid);
    free(wid);

    pthread_cond_destroy(&buffer_not_empty);
    pthread_cond_destroy(&buffer_not_filled);
    pthread_mutex_destroy(&buffer_lock);

    return 0;

}