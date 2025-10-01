#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>


// Protocol message structure
typedef struct MessageHeader{
    char command[100];
    int key;
    int value_size;
    

} MessageHeader;

typedef struct Node
{
    int key;
    char* value;
    struct Node* next;

} Node;


Node* head = NULL;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER; 

int check_key(int key)
{
    Node* ptr = head;

    while(ptr)
    {
        if(ptr->key == key)
            return 1;
        ptr = ptr->next;
    }
    return 0;

}


int start_server(int portno)
{
    int sockfd;
    struct sockaddr_in serv_addr;

    /* create socket */
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        printf("ERROR opening socket\n");
        exit(1);
    } 
        

    /* fill in port number to listen on. IP address can be anything (INADDR_ANY) */

    memset((char *) &serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(portno);

    /* bind socket to this port number on this machine */

    if (bind(sockfd, (struct sockaddr *) &serv_addr,
            sizeof(serv_addr)) < 0)
    {   
        printf("ERROR on binding\n");
        exit(1);
    } 
            
    
    /* listen for incoming connection requests */

    listen(sockfd,5);
    return sockfd;

}

Node* create_node(int key, int key_size)
{

    Node *ptr = malloc(sizeof(Node));
    ptr->key = key;
    ptr->value = malloc(key_size);
    ptr->next = NULL;
    return ptr;

}

int store_new_key(int key, int key_size,char *msg)
{
    pthread_mutex_lock(&lock);
    if(check_key(key))
    {
        pthread_mutex_unlock(&lock);
        return 0;
    }

    Node* ptr = create_node(key, key_size);
    strcpy(ptr->value,msg);
    if(head == NULL)
        head = ptr;
    else
    {
        ptr->next = head;
        head = ptr;
    }

    pthread_mutex_unlock(&lock);
    return 1;
}


void send_key_to_client(Node *ptr, int sockfd)
{
    MessageHeader header;
    strcpy(header.command, "read");
    if(ptr == NULL)
    {
        header.key = htonl(-1);
        header.value_size = htonl(0); 
    }
    else
    {
        header.key = htonl(1);
        header.value_size = htonl(strlen(ptr->value)+1); 
    }
    
    send(sockfd, &header,sizeof(MessageHeader),0);
    
    if(ptr)
    {
        send(sockfd,ptr->value,strlen(ptr->value)+1,0);
    }

}


void find_key_value(int key,int sockfd)
{
    
    pthread_mutex_lock(&lock);
    Node *ptr = head;
    while(ptr)
    {
        if(ptr->key == key)
        {
            send_key_to_client(ptr, sockfd);
            pthread_mutex_unlock(&lock);
            return;
        }
        
        ptr = ptr->next;
    }

    send_key_to_client(ptr, sockfd);
    pthread_mutex_unlock(&lock);
    return;

}

int update_key(int key, int key_size, char * msg)
{
    pthread_mutex_lock(&lock);

    Node *ptr = head;
    while(ptr)
    {
        if(ptr->key == key)
        {
            free(ptr->value);
            ptr->value = malloc(key_size);
            strcpy(ptr->value,msg);
            pthread_mutex_unlock(&lock);
            return 1;
        }
        
        ptr = ptr->next;
    }
    
    pthread_mutex_unlock(&lock);
    return 0;

}

int delete_key(int key)
{
    
    pthread_mutex_lock(&lock);
    Node *ptr = head;
    Node *prv = NULL;

    if(head == NULL)
    {   
        pthread_mutex_unlock(&lock);
        return 0;
    }

    if(ptr->key == key)
    {
        head = ptr->next;
        free(ptr->value);
        free(ptr);
        pthread_mutex_unlock(&lock);
        return 1;
    }

    ptr = head->next;
    prv = head;

    while(ptr)
    {
        if(ptr->key == key)
        {
            prv->next = ptr->next;
            free(ptr->value);
            free(ptr);
            pthread_mutex_unlock(&lock);
            return 1;
        }
        ptr = ptr->next;
        prv = prv->next;

    }

    pthread_mutex_unlock(&lock);

    return 0;
}

void send_status(int status, int sockfd)
{   

    char succ[] = "[OK]";
    char fail[] = "[NOT OK]";
    if( status == 1)
    {
        send(sockfd,succ,sizeof(succ),0);
    } 
    else
    {
        send(sockfd,fail,sizeof(fail),0);
    }

    return;

}


void* deal_with_client(void* arg) 
{
    int *sockfd_ptr = (int *)arg;
    
    int sockfd = *sockfd_ptr;
    MessageHeader header;
    int bytes_received;
    char* msg;
    int status;

    while(1)
    {   
        status = 0;
        memset(&header,0,sizeof(header));
        bytes_received = recv(sockfd, &header, sizeof(MessageHeader), 0);
        if(bytes_received==0)
        {
            printf("client disconnected\n");
            free(sockfd_ptr);
            return NULL;
        }

        if(strcmp(header.command,"create")==0)
        {
            header.key = ntohl(header.key);
            header.value_size = ntohl(header.value_size);
            msg = malloc(header.value_size);
            recv(sockfd,msg,header.value_size, 0);
            status = store_new_key(header.key,header.value_size,msg);
            send_status(status,sockfd);
            free(msg);
        }

        else if(strcmp(header.command,"read")==0)
        {
            header.key = ntohl(header.key);
            find_key_value(header.key, sockfd);
        }

        else if(strcmp(header.command,"update")==0)
        {
            header.key = ntohl(header.key);
            header.value_size = ntohl(header.value_size);
            msg = malloc(header.value_size);
            recv(sockfd,msg,header.value_size, 0);
            status = update_key(header.key,header.value_size,msg);
            free(msg);
            send_status(status,sockfd);
        }


        else if(strcmp(header.command,"delete")==0)
        {
            header.key = ntohl(header.key);
            status = delete_key(header.key);
            send_status(status,sockfd);
        }
            
    }

}

void accept_client(int sockfd)
{
    int newsockfd, clilen;
    struct sockaddr_in cli_addr;
    int* newsockptr;
    pthread_t tid;

    while(1)
    {
        memset(&cli_addr,0,sizeof(cli_addr));
        clilen = sizeof(cli_addr);
        newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, &clilen);
        if (newsockfd < 0)
        {
            printf("client connection rejected\n");
        } 
        else
        {
            newsockptr = malloc(sizeof(int));
            *newsockptr = newsockfd; 
            if (pthread_create(&tid, NULL, deal_with_client, newsockptr) != 0) 
            {
                perror("Thread");
                close(newsockfd);
                free(newsockptr);
            }
            
            printf("new client connected\n");
            pthread_detach(tid); 
            
        }

    }
    
    return;
}


int main(int argc, char* argv[])
{   
    if(argc != 2)
    {
        printf("provide server port\n");
        exit(1);
    }
    
    int portno = atoi(argv[1]);
    int server_fd = start_server(portno);

    accept_client(server_fd);

    return 0;

}