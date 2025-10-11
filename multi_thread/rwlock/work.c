#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <wait.h>
#include <pthread.h>
#include <unistd.h> 


int total_reads = 56;
int total_writes = 5;

int read_count=0;
int write_count=0;

int reader_count=0 , writer_waiting_count=0, is_writing = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t db_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t can_write = PTHREAD_COND_INITIALIZER;
pthread_cond_t can_read = PTHREAD_COND_INITIALIZER;
pthread_mutex_t read_mutex = PTHREAD_MUTEX_INITIALIZER;


void* writer_handler(void* arg)
{
    int exit_flag = 0;
    int id = *(int *)arg;

    while(1)
    {
        pthread_mutex_lock(&mutex);
        writer_waiting_count++;
        
        while( reader_count>0 || is_writing )
        {   
            pthread_cond_wait(&can_write,&mutex);
        }

        is_writing = 1;
        pthread_mutex_unlock(&mutex);


        //------------- WRITING REGION STARTS--------------------//

        

        if(write_count < total_writes)
        {
            write_count++;
            printf("[WRITER %d] : count = %d\n",id, write_count);
            sleep(1);
        }
        else
        {
            exit_flag = 1;
        }
        

        //------------- WRITING REGION ENDS-----------------------//

        pthread_mutex_lock(&mutex);
        writer_waiting_count--;
        if(writer_waiting_count==0)
        {
            pthread_cond_broadcast(&can_read);
        }
        else
        {
            pthread_cond_broadcast(&can_write);
        }
        is_writing = 0;
        pthread_mutex_unlock(&mutex);
        sleep(3);
        if(exit_flag)
            return NULL;
    }

}

void* reader_handler(void* arg)
{

    int exit_flag = 0;
    int id = *(int *)arg;
    int incremented = 0;

    while(1)
    {
        incremented = 0;

        pthread_mutex_lock(&mutex);

        while(is_writing || writer_waiting_count>0)
        {
            pthread_cond_wait(&can_read,&mutex);
        }

        reader_count ++;
        pthread_mutex_unlock(&mutex);


        //------------- READING REGION STARTS --------------------//
        pthread_mutex_lock(&read_mutex);
        if(read_count < total_reads)
        {
            read_count++;
            incremented = 1;
        }
        pthread_mutex_unlock(&read_mutex);

        if(incremented)
        {
            printf("[READER %d] : count = %d\n",id, read_count);
            sleep(3);
        }
        pthread_mutex_lock(&read_mutex);
        if(read_count == total_reads)
        {
            exit_flag = 1;
        }
        pthread_mutex_unlock(&read_mutex);
        
        //------------- READING REGION ENDS -----------------------//

        pthread_mutex_lock(&mutex);
        reader_count--;
        if(reader_count == 0)
        {
            pthread_cond_broadcast(&can_write);
        }

        pthread_mutex_unlock(&mutex);

        sleep(2);
        if(exit_flag)
            return NULL;

    }

}

int main(int argc, char *argv[])
{

    pthread_t *writer, *reader;
    int no_of_readers, no_of_writers;

    if(argc !=  3)
    {
        printf("please enter the format {%s} {#readers} {#writers}\n",argv[0]);
    }

    no_of_readers = atoi(argv[1]);
    no_of_writers = atoi(argv[1]);

    writer = (pthread_t *)malloc(sizeof(pthread_t)*no_of_writers);
    reader = (pthread_t *)malloc(sizeof(pthread_t)*no_of_readers);

    int *writerids = (int *)malloc(sizeof(int)*no_of_writers);
    int *readerids =  (int *)malloc(sizeof(int)*no_of_readers);

    for(int i=0;i<no_of_writers;i++)
    {
        writerids[i]=i+1;
        pthread_create(&writer[i],NULL,writer_handler,&writerids[i]);
    }
    
    for(int i=0;i<no_of_readers;i++)
    {
        readerids[i]=i+1;
        pthread_create(&reader[i],NULL,reader_handler,&readerids[i]);
    }


    for(int i=0;i<no_of_writers;i++)
    {
        pthread_join(writer[i], NULL);
    }
    
    for(int i=0;i<no_of_readers;i++)
    {
        pthread_join(reader[i], NULL);
    }

    // Clean up
    free(writer);
    free(reader);
    free(writerids);
    free(readerids);


    return 0;
}