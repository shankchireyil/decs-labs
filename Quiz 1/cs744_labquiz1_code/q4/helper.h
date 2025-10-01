#ifndef HELPER_H
#define HELPER_H

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_PAYLOAD_SIZE 1024

#define TMP_DIR "/tmp/rpc/"
#define SERVER_SOCKET_PATH "/tmp/rpc/server.sock"
#define CLIENT_SOCKET_PATH "/tmp/rpc/client.sock"

#define FILE_PERM 0644

#define COMPILE_HEADER ":: Compilation Error ::\n"
#define RUNTIME_HEADER ":: Runtime Error ::\n"
#define OUTPUT_HEADER ":: Runtime Output ::\n"

typedef struct {
    int is_last;
    size_t payload_size;
    char payload[MAX_PAYLOAD_SIZE];
} message_t;

void create_tmp_dir() {
    struct stat st;
    if (stat(TMP_DIR, &st) == -1) {
        if (mkdir(TMP_DIR, 0700) != 0) {
            printf("Failed to create temp directory: %s\n", TMP_DIR);
            exit(EXIT_FAILURE);
        }
    } else if (!S_ISDIR(st.st_mode)) {
        printf("%s exists but is not a directory\n", TMP_DIR);
        exit(EXIT_FAILURE);
    }
}

struct sockaddr_un get_addr(const char* socket_path) {
    struct sockaddr_un addr;

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

    return addr;
}

/**
 * @brief Compiles a C source file into a binary executable
 *
 * Forks a child process to compile the given source file using gcc.
 * Compilation output (stdout) is redirected to /dev/null, while
 * compilation errors (stderr) are captured in the specified error file
 *
 * @param source_path Path to the C source file to compile
 * @param binary_path Path where the compiled binary should be saved
 * @param error_path Path to file where compilation errors will be written
 *
 * @return 0 on successful compilation, -1 on failure (compilation error or fork
 * failure)
 *
 * @example
 * // Compile hello.c into hello binary, capture errors in compile_errors.log
 * int result = compile_source("hello.c", "hello", "compile_errors.txt");
 * if (result == 0)
 *     printf("Compilation successful\n");
 * else
 *     printf("Compilation failed - check compile_errors.txt\n");
 */
int compile_source(const char* source_path, const char* binary_path,
                   const char* error_path) {
    pid_t pid = fork();
    if (pid < 0) {
        printf("Failed to fork for compilation\n");
        return -1;
    } else if (pid == 0) {
        int dev_null = open("/dev/null", O_WRONLY);
        if (dev_null < 0) {
            printf("Failed to dev file: /dev/null\n");
            exit(EXIT_FAILURE);
        }

        int error_fd =
            open(error_path, O_WRONLY | O_CREAT | O_TRUNC, FILE_PERM);
        if (error_fd < 0) {
            printf("Failed to open file: %s\n", error_path);
            close(dev_null);
            exit(EXIT_FAILURE);
        }

        write(error_fd, COMPILE_HEADER, sizeof(COMPILE_HEADER) - 1);

        dup2(dev_null, STDOUT_FILENO);
        dup2(error_fd, STDERR_FILENO);

        execlp("gcc", "gcc", "-o", binary_path, source_path, NULL);

        printf("Failed to exec gcc\n");
        close(dev_null);
        close(error_fd);
        exit(EXIT_FAILURE);
    }

    int status;
    waitpid(pid, &status, 0);

    return (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : -1;
}

/**
 * @brief Executes a binary and captures its output and errors
 *
 * Forks a child process to execute the specified binary. The program's stdout
 * is redirected to the output file, and stderr is redirected to the error file
 *
 * @param binary_path Path to the binary executable to run
 * @param output_path Path to file where program output (stdout) will be written
 * @param error_path Path to file where runtime errors (stderr) will be written
 *
 * @return 0 if program executed and exited normally (exit code 0), -1 otherwise
 *
 * @example
 * // Execute ./hello binary, capture output and errors
 * int result = execute_binary("./hello", "program_output.txt",
 *                             "runtime_errors.txt");
 * if (result == 0)
 *     printf("Program executed successfully\n");
 * else
 *     printf("Program execution failed or returned non-zero exit code\n");
 */
int execute_binary(const char* binary_path, const char* output_path,
                   const char* error_path) {
    pid_t pid = fork();
    if (pid < 0) {
        printf("Failed to fork for execution\n");
        return -1;
    } else if (pid == 0) {
        int output_fd =
            open(output_path, O_WRONLY | O_CREAT | O_TRUNC, FILE_PERM);
        if (output_fd < 0) {
            printf("Failed to open file: %s\n", output_path);
            exit(EXIT_FAILURE);
        }

        int error_fd =
            open(error_path, O_WRONLY | O_CREAT | O_TRUNC, FILE_PERM);
        if (error_fd < 0) {
            printf("Failed to open file: %s\n", error_path);
            close(output_fd);
            exit(EXIT_FAILURE);
        }

        write(output_fd, OUTPUT_HEADER, sizeof(OUTPUT_HEADER) - 1);
        write(error_fd, RUNTIME_HEADER, sizeof(RUNTIME_HEADER) - 1);

        dup2(output_fd, STDOUT_FILENO);
        dup2(error_fd, STDERR_FILENO);

        execlp(binary_path, binary_path, NULL);

        printf("Failed to exec binary: %s\n", binary_path);
        close(output_fd);
        close(error_fd);
        exit(EXIT_FAILURE);
    }

    int status;
    waitpid(pid, &status, 0);

    return (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : -1;
}

#endif  // HELPER_H
