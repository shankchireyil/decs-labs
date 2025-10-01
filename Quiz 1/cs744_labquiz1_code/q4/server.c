#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "helper.h"

#define TMP_SOURCE_FILE "/tmp/rpc/source.c"
#define TMP_BINARY_FILE "/tmp/rpc/a.out"
#define TMP_OUTPUT_FILE "/tmp/rpc/output.log"
#define TMP_ERROR_FILE "/tmp/rpc/error.log"

int main() {
    create_tmp_dir();

    struct sockaddr_un server_addr = get_addr(SERVER_SOCKET_PATH);
    struct sockaddr_un client_addr = get_addr(CLIENT_SOCKET_PATH);

    int sock_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (sock_fd < 0) {
        printf("Failed to create socket: %s\n", SERVER_SOCKET_PATH);
        return EXIT_FAILURE;
    }

    unlink(SERVER_SOCKET_PATH);

    if (bind(sock_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) <
        0) {
        printf("Failed to bind socket: %s\n", SERVER_SOCKET_PATH);
        close(sock_fd);
        return EXIT_FAILURE;
    }

    FILE* source_fp = fopen(TMP_SOURCE_FILE, "w");
    if (!source_fp) {
        printf("Failed to open file: %s\n", TMP_SOURCE_FILE);
        return EXIT_FAILURE;
    }

    message_t message;

    /* --------------------------- START: PART B ---------------------------- */

    do {
        // TODO: Reset message

        // TODO: Receive message from client, check for errors

        // TODO: Write payload to source file, check for errors

    } while (1);  // TODO: When to stop?

    /* ---------------------------- END: PART B ----------------------------- */

    fclose(source_fp);

    const char* log_file;

    /* --------------------------- START: PART C ---------------------------- */

    /*
     * TODO:
     * Compile the source code using compile_source function
     * If compilation fails, set log_file to error log file and skip execution
     * If compilation succeeds, execute the binary using execute_binary function
     * If execution fails, set log_file to error log file
     * If execution succeeds, set log_file to output log file
     */

    /* ---------------------------- END: PART C ----------------------------- */

    FILE* log_fp = fopen(log_file, "r");
    if (!log_fp) {
        printf("Failed to open file: %s\n", log_file);
        close(sock_fd);
        return EXIT_FAILURE;
    }

    /* --------------------------- START: PART D ---------------------------- */

    do {
        // TODO: Reset message

        // TODO: Read from log file, check for errors

        // TODO: Set message fields

        // TODO: Send message to client, check for errors

    } while (1);  // TODO: When to stop?

    /* ---------------------------- END: PART D ----------------------------- */

    fclose(log_fp);
    close(sock_fd);
    return EXIT_SUCCESS;
}
