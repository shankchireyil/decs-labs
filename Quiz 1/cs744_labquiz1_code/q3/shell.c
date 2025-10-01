#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64
#define MAX_NUM_STRINGS 64

/* Type of command for the shell to interpret and execute */
enum command_type {
    FOREGROUND_COMMAND, // Command Type: 0
    SERIAL_COMMAND,     // Command Type: 1
    PARALLEL_COMMAND    // Command Type: 2
};

/**
 * Splits the command string by space and returns the array of tokens
 *
 * @param line: the input string
 * @return the array of tokens
 *
 * @warning DO NOT MODIFY THIS FUNCTION
 */
char **tokenize_commands(char *line)
{
    int token_no = 0;
    char **tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
    char *token = strtok(line, " \n\t");

    while (token != NULL && token_no < MAX_NUM_TOKENS) {
        tokens[token_no] = (char *)malloc(strlen(token) + 1);
        strcpy(tokens[token_no++], token);
        token = strtok(NULL, " \n\t");
    }
    tokens[token_no] = NULL;
#ifdef DEBUG
    printf("\n");
    for (int i = 0; i < token_no; i++)
        printf("token: %s\n", tokens[i]);
#endif
    return tokens;
}

/**
 * Splits the input line (line) by delimeter,
 * into individual command strings and sets command tye
 *
 * @param line: the input string
 * @param strings: the array of tokens to be returned
 * @param command_type: the type of command to be returned
 * @return the number of command strings found in the input line
 *
 * @warning DO NOT MODIFY THIS FUNCTION
 */
int tokenize_input(char *line, char **strings, int *command_type)
{
    int num_strings = 0;
    char *delimiter = NULL;
    *command_type = FOREGROUND_COMMAND;

    if (strstr(line, "&&")) {
        *command_type = SERIAL_COMMAND;
        delimiter = "&&";
    } else if (strstr(line, "&")) {
        *command_type = PARALLEL_COMMAND;
        delimiter = "&";
    }

    if (delimiter != NULL) {
        char *token = strtok(line, delimiter);
        while (token != NULL && num_strings < MAX_NUM_STRINGS) {
            strings[num_strings] = (char *)malloc(strlen(token) + 2);
            strcpy(strings[num_strings], token);
            strcat(strings[num_strings], "\n");
            num_strings++;
            token = strtok(NULL, delimiter);
        }
    } else {
        strings[num_strings] = (char *)malloc(strlen(line) + 1);
        strcpy(strings[num_strings++], line);
    }

#ifdef DEBUG
    printf("\nCommand Type: %d\n", *command_type);
    for (int i = 0; i < num_strings; i++)
        printf("String %d: %s", i + 1, strings[i]);
#endif

    return num_strings;
}

/**
 * Prints the shell prompt and takes input from user
 *
 * @param line: the input string
 * @param status: the status character for the last command
 *
 * @warning DO NOT MODIFY THIS FUNCTION
 */
void prompt(char *line, char status)
{
    bzero(line, sizeof(line));
    printf("(%c) cs744@lab-exam $ ", status);
    scanf("%[^\n]", line);
    getchar();
}

/* START: You may add your custom functions and global variables here */


/* END: End adding your custom functions here */

int main(int argc, char *argv[])
{
    char line[MAX_INPUT_SIZE];
    char *strings[MAX_NUM_STRINGS];
    char **tokens;
    int command_type, num_strings;

    char status[3] = {'o', '*', 'x'};
    int curr_status = 0; // 0: 'o', 1: '*', 2: 'x'

    /* START: You may add your local variables here */


    /* END: End adding your local variables here */

    /* START:
     * Start adding your code here
     * Hint: Set ups signal handler for PART C and PART E
     */
    

    /* END: End adding your code here */

    while (1) {
        /* START PART D:
         * Add code here
         * Hint: You need to find the current status before showing the prompt.
         */
        

        /* END PART D: End adding your code here */

        /* Shell Prompt: Taking input from user*/
        prompt(line, status[curr_status]);

        /* Finding out type of command and
         * Creating an array of command strings from the input line
         * Eg,
         * For the line "sleep 10 && pwd"
         * strings[0] is "sleep 10 ", strings[1] is " pwd"
         * command_type is SERIAL_COMMAND (2)
         */
        num_strings = tokenize_input(line, strings, &command_type);

        for (int i = 0; i < num_strings; i++) {
            tokens = tokenize_commands(strings[i]);

            if (tokens[0] == NULL || tokens[0][0] == ' ')
                continue;

            /* START PART E:
             * Add code here
             * Hint:
             * - Use SIGTSTP (Ctrl+Z) to suspend and
             * - Implement "fg" command to send
             *   SIGCONT signal to continue a suspended process
             */
            

            /* END PART E: End adding your code here */

            switch (command_type) {
            case FOREGROUND_COMMAND:
                /* START PART A:
                 * Add code here
                 * Hint:
                 * You need to execute the instruction and wait for this process to end before showing prompt again.
                 */
                

                /* END PART A: Stop adding code */
                break;
            case SERIAL_COMMAND:
                /* START PART B:
                 * Add code here
                 * Hint:
                 * You need to execute num_strings number of instructions in serial.
                 * All process must end before showing prompt again.
                 */
                

                /* END PART B: Stop adding code */
                break;
            case PARALLEL_COMMAND:
                /* START PART C:
                 * Add code here
                 * Hint:
                 * You need to execute num_strings number of instructions in parallel in background.
                 * Don't wait for the processes to end for showing the prompt.
                 *
                 * [The child should be reaped ASAP without requiring any manual intervention.]
                 */
                

                /* END PART C: Stop adding code */
                break;

            default:
                continue;
            }
        }

        for (int i = 0; i < num_strings; i++)
            free(strings[i]);
        for (int i = 0; tokens[i] != NULL; i++)
            free(tokens[i]);
        free(tokens);
    }

    return 0;
}