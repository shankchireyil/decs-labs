#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 4096
#define MAX_LINE_LENGTH 1024

// Protocol constants (must match server)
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

int server_socket = -1;  // Global socket for server connection

void error(char *msg) {
    perror(msg);
    exit(1);
}

void print_error_message(int error_code) {
    switch (error_code) {
        case RESP_KEY_EXISTS:
            printf("ERROR: Key already exists\n");
            break;
        case RESP_KEY_NOT_FOUND:
            printf("ERROR: Key not found\n");
            break;
        case RESP_ERROR:
            printf("ERROR: Operation failed\n");
            break;
        default:
            printf("ERROR: Unknown error\n");
            break;
    }
}

int send_command(int command, int key, char *value, int value_size) {
    if (server_socket == -1) {
        printf("ERROR: Not connected to server\n");
        return -1;
    }
    
    // Prepare and send header
    MessageHeader header;
    header.command = htonl(command);
    header.key = htonl(key);
    header.value_size = htonl(value_size);
    
    if (send(server_socket, &header, sizeof(MessageHeader), 0) < 0) {
        printf("ERROR: Failed to send command\n");
        return -1;
    }
    
    // Send value if present
    if (value_size > 0 && value) {
        int total_sent = 0;
        while (total_sent < value_size) {
            int bytes_sent = send(server_socket, value + total_sent, 
                                value_size - total_sent, 0);
            if (bytes_sent < 0) {
                printf("ERROR: Failed to send value\n");
                return -1;
            }
            total_sent += bytes_sent;
        }
    }
    
    // Receive response header
    MessageHeader response;
    if (recv(server_socket, &response, sizeof(MessageHeader), 0) <= 0) {
        printf("ERROR: Failed to receive response\n");
        return -1;
    }
    
    response.command = ntohl(response.command);
    response.key = ntohl(response.key);
    response.value_size = ntohl(response.value_size);
    
    // Handle response
    if (response.command == RESP_OK) {
        if (response.value_size > 0) {
            // Read response value (for read command)
            char *response_value = malloc(response.value_size + 1);
            if (!response_value) {
                printf("ERROR: Memory allocation failed\n");
                return -1;
            }
            
            int total_received = 0;
            while (total_received < response.value_size) {
                int bytes_received = recv(server_socket, response_value + total_received,
                                        response.value_size - total_received, 0);
                if (bytes_received <= 0) {
                    printf("ERROR: Failed to receive value\n");
                    free(response_value);
                    return -1;
                }
                total_received += bytes_received;
            }
            
            response_value[response.value_size] = '\0';
            printf("%s\n", response_value);
            free(response_value);
        } else {
            printf("OK\n");
        }
    } else {
        print_error_message(response.command);
    }
    
    return 0;
}

int handle_connect(char *server_ip, int port) {
    if (server_socket != -1) {
        printf("ERROR: Already connected to a server\n");
        return -1;
    }
    
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        printf("ERROR: Failed to create socket\n");
        return -1;
    }
    
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        printf("ERROR: Invalid IP address\n");
        close(server_socket);
        server_socket = -1;
        return -1;
    }
    
    if (connect(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("ERROR: Failed to connect to server\n");
        close(server_socket);
        server_socket = -1;
        return -1;
    }
    
    printf("OK\n");
    return 0;
}

int handle_disconnect() {
    if (server_socket == -1) {
        printf("ERROR: Not connected to server\n");
        return -1;
    }
    
    close(server_socket);
    server_socket = -1;
    printf("OK\n");
    return 0;
}

int handle_create(int key, int value_size, char *value) {
    return send_command(CMD_CREATE, key, value, value_size);
}

int handle_read(int key) {
    return send_command(CMD_READ, key, NULL, 0);
}

int handle_update(int key, int value_size, char *value) {
    return send_command(CMD_UPDATE, key, value, value_size);
}

int handle_delete(int key) {
    return send_command(CMD_DELETE, key, NULL, 0);
}

int parse_and_execute_command(char *line) 
{
    char *token;
    char *saveptr;
    
    // Remove newline if present
    line[strcspn(line, "\n")] = 0;
    
    // Parse command
    token = strtok_r(line, " ", &saveptr);
    if (!token) {
        return 0;  // Empty line
    }
    
    if (strcmp(token, "connect") == 0) {
        char *ip = strtok_r(NULL, " ", &saveptr);
        char *port_str = strtok_r(NULL, " ", &saveptr);
        
        if (!ip || !port_str) {
            printf("ERROR: Usage: connect <server-ip> <server-port>\n");
            return -1;
        }
        
        int port = atoi(port_str);
        return handle_connect(ip, port);
        
    } else if (strcmp(token, "disconnect") == 0) {
        return handle_disconnect();
        
    } else if (strcmp(token, "create") == 0) {
        char *key_str = strtok_r(NULL, " ", &saveptr);
        char *size_str = strtok_r(NULL, " ", &saveptr);
        char *value = strtok_r(NULL, "", &saveptr);  // Get rest of string
        
        if (!key_str || !size_str || !value) {
            printf("ERROR: Usage: create <key> <value-size> <value>\n");
            return -1;
        }
        
        int key = atoi(key_str);
        int value_size = atoi(size_str);
        
        if (strlen(value) != value_size) {
            printf("ERROR: Value size mismatch\n");
            return -1;
        }
        
        return handle_create(key, value_size, value);
        
    } else if (strcmp(token, "read") == 0) {
        char *key_str = strtok_r(NULL, " ", &saveptr);
        
        if (!key_str) {
            printf("ERROR: Usage: read <key>\n");
            return -1;
        }
        
        int key = atoi(key_str);
        return handle_read(key);
        
    } else if (strcmp(token, "update") == 0) {
        char *key_str = strtok_r(NULL, " ", &saveptr);
        char *size_str = strtok_r(NULL, " ", &saveptr);
        char *value = strtok_r(NULL, "", &saveptr);  // Get rest of string
        
        if (!key_str || !size_str || !value) {
            printf("ERROR: Usage: update <key> <value-size> <value>\n");
            return -1;
        }
        
        int key = atoi(key_str);
        int value_size = atoi(size_str);
        
        if (strlen(value) != value_size) {
            printf("ERROR: Value size mismatch\n");
            return -1;
        }
        
        return handle_update(key, value_size, value);
        
    } else if (strcmp(token, "delete") == 0) {
        char *key_str = strtok_r(NULL, " ", &saveptr);
        
        if (!key_str) {
            printf("ERROR: Usage: delete <key>\n");
            return -1;
        }
        
        int key = atoi(key_str);
        return handle_delete(key);
        
    } else {
        printf("ERROR: Unknown command: %s\n", token);
        return -1;
    }
}

void interactive_mode() {
    char line[MAX_LINE_LENGTH];
    
    printf("KV Client - Interactive Mode\n");
    printf("Available commands:\n");
    printf("  connect <server-ip> <server-port>\n");
    printf("  disconnect\n");
    printf("  create <key> <value-size> <value>\n");
    printf("  read <key>\n");
    printf("  update <key> <value-size> <value>\n");
    printf("  delete <key>\n");
    printf("  quit\n\n");
    
    while (1) {
        printf("kv> ");
        fflush(stdout);
        
        if (!fgets(line, sizeof(line), stdin)) {
            break;
        }
        
        // Remove newline and check for quit
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, "quit") == 0) {
            break;
        }
        
        if (strlen(line) > 0) {
            parse_and_execute_command(line);
        }
    }
    
    if (server_socket != -1) {
        close(server_socket);
    }
}

void batch_mode(char *filename) 
{
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("ERROR: Cannot open file %s\n", filename);
        return;
    }
    
    char line[MAX_LINE_LENGTH];
    int line_number = 1;
    
    printf("KV Client - Batch Mode (file: %s)\n\n", filename);
    
    while (fgets(line, sizeof(line), file)) 
    {
        printf("Line %d: %s", line_number, line);
        parse_and_execute_command(line);
        line_number++;
        printf("\n");
    }
    
    fclose(file);
    
    if (server_socket != -1) {
        close(server_socket);
    }
}

int main(int argc, char *argv[]) 
{
    if (argc < 2 || argc > 3) 
    {
        fprintf(stderr, "Usage: %s <interactive|batch> [filename]\n", argv[0]);
        exit(1);
    }
    
    if (strcmp(argv[1], "interactive") == 0) 
    {
        if (argc != 2) 
        {
            fprintf(stderr, "ERROR: Interactive mode takes no additional arguments\n");
            exit(1);
        }
        interactive_mode();
        
    } else if (strcmp(argv[1], "batch") == 0) 
    {
        if (argc != 3) 
        {
            fprintf(stderr, "ERROR: Batch mode requires a filename\n");
            exit(1);
        }
        batch_mode(argv[2]);
        
    } else 
    {
        fprintf(stderr, "ERROR: Mode must be 'interactive' or 'batch'\n");
        exit(1);
    }
    
    return 0;
}
