#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_LINE_LENGTH 4028

// Protocol message structure
typedef struct MessageHeader{
    char command[100];
    int key;
    int value_size;
} MessageHeader;

int server_socket = -1; 

void connect_to_server(char* server_ip, int port)
{
    if(server_socket != -1)
    {
        printf("[NOT OK]: connection already exist\n");
        return;
    }

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if(server_socket < 0) 
    {
        printf("ERROR: Failed to create socket\n");
        return;
    }
    
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    
    if(inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) 
    {
        printf("ERROR: Invalid IP address\n");
        close(server_socket);
        server_socket = -1;
        return;
    }
    
    if (connect( server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr) ) < 0) 
    {
        printf("ERROR: Failed to connect to server\n");
        close(server_socket);
        server_socket = -1;
        return;
    }
    
    printf("[OK]\n");
    return;

}

void get_args(char **arg_arr, char *ptr )
{
    int i=0;
    char *arg;
    while(arg = strtok_r(NULL," ",&ptr))
    {
        arg_arr[i] = arg;
        i++;
        if((*ptr)=='\"')
        {
            arg_arr[i] = ptr;
            break;
        }
    }
    return;
} 


void server_status_message()
{
    char msg[1024];
    recv(server_socket,msg,sizeof(msg), 0);
    printf("%s\n",msg);
}


void create_kv(int key, int val_size, char *val)
{
    MessageHeader header;
    strcpy(header.command, "create");
    header.key = htonl(key);
    header.value_size = htonl(val_size); 

    if(send(server_socket, &header, sizeof(MessageHeader), 0) < 0) 
    {
        printf("ERROR: Failed to send command\n");
    }

    if(send(server_socket, val, val_size, 0) < 0) 
    {
        printf("ERROR: Failed to send message\n");
    }

    return;
}

void read_kv(int key)
{
    MessageHeader header;
    strcpy(header.command, "read");
    header.key = htonl(key);
    header.value_size = htonl(0); 

    if(send(server_socket, &header, sizeof(MessageHeader), 0) < 0) 
    {
        printf("ERROR: Failed to send command\n");
    }

    MessageHeader header_recv;
    memset(&header_recv,0,sizeof(header_recv));
    recv(server_socket, &header_recv, sizeof(MessageHeader), 0);
    int key_size = ntohl(header_recv.value_size);

    if(key_size == 0)
    {
        printf("key [%d]: not found\n",key);
    }
    else
    {
        char *msg = malloc(key_size+1);
        recv(server_socket,msg,key_size, 0);
        printf("key [%d]: %s\n",key,msg);
        free(msg);
    }

}

void update_kv(int key, int val_size, char *val)
{
    MessageHeader header;
    strcpy(header.command, "update");
    header.key = htonl(key);
    header.value_size = htonl(val_size); 

    if(send(server_socket, &header, sizeof(MessageHeader), 0) < 0) 
    {
        printf("ERROR: Failed to send command\n");
    }

    if(send(server_socket, val, val_size, 0) < 0) 
    {
        printf("ERROR: Failed to send message\n");
    }

    return;

}


void delete_kv(int key)
{
    MessageHeader header;
    strcpy(header.command, "delete");
    header.key = htonl(key);
    header.value_size = htonl(0); 

    if(send(server_socket, &header, sizeof(MessageHeader), 0) < 0) 
    {   
        
        printf("ERROR: Failed to send command\n");
    }
}


void string_loop(char* str)
{
    char* ptr;
    char* command = strtok_r(str," ",&ptr);
    char* args[100];
    memset(args,0,sizeof(args));
    get_args(args,ptr);


    if(command)
    {
        if(strcmp(command, "connect")==0)
        {
            connect_to_server(args[0],atoi(args[1]));
        }

        else if(strcmp(command, "create")==0)
        {
            if(server_socket == -1)
            {
                printf("no server connection\n");
                return;
            }
            
            create_kv(atoi(args[0]),atoi(args[1]), args[2]);
            server_status_message();
        }

        else if(strcmp(command, "read")==0)
        {
            
            if(server_socket == -1)
            {
                printf("no server connection\n");
                return;
            }
            read_kv(atoi(args[0]));
        }
           
        else if(strcmp(command, "update")==0)
        {
            
            if(server_socket == -1)
            {
                printf("no server connection\n");
                return;
            }
            printf("command to update\n");
            update_kv(atoi(args[0]),atoi(args[1]), args[2]);
            server_status_message();

        }
            
        else if(strcmp(command, "delete")==0)
        {
            
            if(server_socket == -1)
            {
                printf("no server connection\n");
                return;
            }
            printf("command to delete\n");
            delete_kv(atoi(args[0]));
            server_status_message();
        }
            
        else if(strcmp(command, "disconnect")==0)
        {
            if(server_socket == -1)
            {
                printf("no server connection\n");
                return;
            }

            close(server_socket);
            server_socket = -1;
            printf("[OK]: disconnected\n");
        }
            
        else
        {
            printf("wrong command :%s\n",command);
            return;
        }
        

    }
    else
    {
        printf("wrong command\n");
    }

}


int main(int argc, char* argv[])
{

    if(argc != 2)
    {
        printf("file name missing\n");
        exit(1);
    }

    FILE *file = fopen(argv[1], "r");
    if (!file) 
    {
        printf("ERROR: Cannot open file %s\n", argv[1]);
        return 0;
    }

    char line[MAX_LINE_LENGTH];
    int line_number = 1;
    
    while (fgets(line, sizeof(line), file)) 
    {
        line[strcspn(line, "\n")] = '\0';
        printf("Line %d: %s\n", line_number, line);
        string_loop(line);
        line_number++;
        printf("\n");
        sleep(1);
    }

    return 0;
}
