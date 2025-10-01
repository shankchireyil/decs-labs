#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

#include "helper.h"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <source_file.c>\n", argv[0]);
        return EXIT_FAILURE;
    }
    char *source_file = argv[1];

    create_tmp_dir();

    struct sockaddr_un server_addr = get_addr(SERVER_SOCKET_PATH);
    struct sockaddr_un client_addr = get_addr(CLIENT_SOCKET_PATH);

    int sock_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (sock_fd < 0) {
        printf("Failed to create socket: %s\n", CLIENT_SOCKET_PATH);
        return EXIT_FAILURE;
    }

    unlink(CLIENT_SOCKET_PATH);

    if (bind(sock_fd, (struct sockaddr *)&client_addr, sizeof(client_addr)) <
        0) {
        printf("Failed to bind socket: %s\n", CLIENT_SOCKET_PATH);
        close(sock_fd);
        return EXIT_FAILURE;
    }

    FILE *source_fp = fopen(source_file, "r");
    if (!source_fp) {
        printf("Failed to open file: %s\n", source_file);
        close(sock_fd);
        return EXIT_FAILURE;
    }

    message_t message;

    /* --------------------------- START: PART A ---------------------------- */

    do {
        // TODO: Reset message

        // TODO: Read from source file, check for errors

        // TODO: Set message fields

        // TODO: Send message to server, check for errors

    } while (1);  // TODO: When to stop?

    fclose(source_fp);

    /* ---------------------------- END: PART A ----------------------------- */

    /* --------------------------- START: PART E ---------------------------- */
    do {
        // TODO: Reset message

        // TODO: Receive message from server, check for errors

        // TODO: Write payload to stdout

    } while (1);  // TODO: When to stop?

    /* --------------------------- END: PART E ---------------------------- */

    close(sock_fd);
    return EXIT_SUCCESS;
}
