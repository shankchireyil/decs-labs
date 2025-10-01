#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_KEY_VALUE_PAIRS 1000
#define BUFFER_SIZE 4096

// Structure to store key-value pairs
typedef struct {
    int key;
    char *value;
    int is_used;
} KeyValuePair;

// Global key-value store
KeyValuePair kv_store[MAX_KEY_VALUE_PAIRS];

// Protocol constants
#define CMD_CREATE 1
#define CMD_READ 2
#define CMD_UPDATE 3
#define CMD_DELETE 4

#define RESP_OK 0
#define RESP_KEY_EXISTS 1
#define RESP_KEY_NOT_FOUND 2
#define RESP_ERROR 3

// Protocol message structure
typedef struct {
    int command;
    int key;
    int value_size;
} MessageHeader;

void error(char *msg) {
    perror(msg);
    exit(1);
}

void init_kv_store() 
{
    for (int i = 0; i < MAX_KEY_VALUE_PAIRS; i++) 
    {
        kv_store[i].is_used = 0;
        kv_store[i].value = NULL;
    }
}

int find_key(int key) {
    for (int i = 0; i < MAX_KEY_VALUE_PAIRS; i++) {
        if (kv_store[i].is_used && kv_store[i].key == key) {
            return i;
        }
    }
    return -1;
}

int find_empty_slot() {
    for (int i = 0; i < MAX_KEY_VALUE_PAIRS; i++) {
        if (!kv_store[i].is_used) {
            return i;
        }
    }
    return -1;
}

int handle_create(int key, char *value, int value_size) {
    if (find_key(key) != -1) {
        return RESP_KEY_EXISTS;
    }
    
    int slot = find_empty_slot();
    if (slot == -1) {
        return RESP_ERROR;
    }
    
    kv_store[slot].key = key;
    kv_store[slot].value = malloc(value_size + 1);
    if (!kv_store[slot].value) {
        return RESP_ERROR;
    }
    
    memcpy(kv_store[slot].value, value, value_size);
    kv_store[slot].value[value_size] = '\0';
    kv_store[slot].is_used = 1;
    
    return RESP_OK;
}

int handle_read(int key, char **value, int *value_size) {
    int slot = find_key(key);
    if (slot == -1) {
        return RESP_KEY_NOT_FOUND;
    }
    
    *value = kv_store[slot].value;
    *value_size = strlen(kv_store[slot].value);
    return RESP_OK;
}

int handle_update(int key, char *value, int value_size) {
    int slot = find_key(key);
    if (slot == -1) {
        return RESP_KEY_NOT_FOUND;
    }
    
    free(kv_store[slot].value);
    kv_store[slot].value = malloc(value_size + 1);
    if (!kv_store[slot].value) {
        kv_store[slot].is_used = 0;
        return RESP_ERROR;
    }
    
    memcpy(kv_store[slot].value, value, value_size);
    kv_store[slot].value[value_size] = '\0';
    
    return RESP_OK;
}

int handle_delete(int key) {
    int slot = find_key(key);
    if (slot == -1) {
        return RESP_KEY_NOT_FOUND;
    }
    
    free(kv_store[slot].value);
    kv_store[slot].value = NULL;
    kv_store[slot].is_used = 0;
    
    return RESP_OK;
}

void handle_client(int client_socket) 
{
    MessageHeader header;
    char *buffer = NULL;
    int bytes_received;
    
    printf("Client connected. Handling requests...\n");
    
    while (1) {
        // Read message header
        bytes_received = recv(client_socket, &header, sizeof(MessageHeader), 0);
        if (bytes_received <= 0) {
            printf("Client disconnected.\n");
            break;
        }
        
        // Convert from network byte order
        header.command = ntohl(header.command);
        header.key = ntohl(header.key);
        header.value_size = ntohl(header.value_size);
        
        printf("Received command: %d, key: %d, value_size: %d\n", 
               header.command, header.key, header.value_size);
        
        // Allocate buffer for value if needed
        if (header.value_size > 0) {
            buffer = malloc(header.value_size);
            if (!buffer) {
                int response = htonl(RESP_ERROR);
                send(client_socket, &response, sizeof(int), 0);
                continue;
            }
            
            // Read value data
            int total_received = 0;
            while (total_received < header.value_size) 
            {
                bytes_received = recv(client_socket, buffer + total_received, 
                                    header.value_size - total_received, 0);
                if (bytes_received <= 0) {
                    free(buffer);
                    printf("Client disconnected during value transfer.\n");
                    return;
                }
                total_received += bytes_received;
            }
        }
        
        // Process command
        int response_code;
        char *response_value = NULL;
        int response_value_size = 0;
        
        switch (header.command) {
            case CMD_CREATE:
                response_code = handle_create(header.key, buffer, header.value_size);
                break;
                
            case CMD_READ:
                response_code = handle_read(header.key, &response_value, &response_value_size);
                break;
                
            case CMD_UPDATE:
                response_code = handle_update(header.key, buffer, header.value_size);
                break;
                
            case CMD_DELETE:
                response_code = handle_delete(header.key);
                break;
                
            default:
                response_code = RESP_ERROR;
                break;
        }
        
        // Send response header
        MessageHeader response_header;
        response_header.command = htonl(response_code);
        response_header.key = 0;
        response_header.value_size = htonl(response_value_size);
        
        send(client_socket, &response_header, sizeof(MessageHeader), 0);
        
        // Send response value if applicable (for read command)
        if (response_code == RESP_OK && response_value_size > 0) {
            send(client_socket, response_value, response_value_size, 0);
        }
        
        if (buffer) {
            free(buffer);
            buffer = NULL;
        }
    }
}

int main(int argc, char *argv[]) {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len;
    
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <IP> <port>\n", argv[0]);
        exit(1);
    }
    
    // Initialize key-value store
    init_kv_store();
    
    // Create socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) 
    {
        error("ERROR opening socket");
    }
    
    // Allow socket reuse
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        error("ERROR setting socket options");
    }
    
    // Setup server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(atoi(argv[2]));
    
    if (inet_pton(AF_INET, argv[1], &server_addr.sin_addr) <= 0) {
        error("ERROR invalid IP address");
    }
    
    // Bind socket
    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        error("ERROR on binding");
    }
    
    // Listen for connections
    if (listen(server_socket, 5) < 0) {
        error("ERROR on listen");
    }
    
    printf("KV Server listening on %s:%s\n", argv[1], argv[2]);
    
    // Accept and handle clients one at a time
    while (1) 
    {
        client_len = sizeof(client_addr);
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        
        if (client_socket < 0) 
        {
            perror("ERROR on accept");
            continue;
        }
        
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        printf("New client connected from %s:%d\n", client_ip, ntohs(client_addr.sin_port));
        
        handle_client(client_socket);
        close(client_socket);
    }
    
    close(server_socket);
    return 0;
}
