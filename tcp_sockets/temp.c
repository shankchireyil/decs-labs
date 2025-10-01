#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef enum Command { CREATE, READ, UPDATE, DELETE } command;

void handle(command cmd) 
{
    printf("%i\n",cmd);
    
    switch (cmd) {
        case CREATE: printf("Creating...\n"); break;
        case READ:   printf("Reading...\n"); break;
        case UPDATE: printf("Updating...\n"); break;
        case DELETE: printf("Deleting...\n"); break;
        default:     printf("Unknown!\n"); break;
    }
}

int main() {
    handle(READ);
}
