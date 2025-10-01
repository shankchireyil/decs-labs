#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define INTERVAL 3 // Heartbeat interval in seconds

volatile int received_heartbeats = 0;

/* --- START Define your Signal Handler's Here --- */

/* --- END of Signal Handlers --- */

int main(int argc, char *argv[]) {

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <heartbeat_count> <miss_threshold>\n", argv[0]);
        exit(1);
    }
    int heartbeat_count = atoi(argv[1]);
    int miss_threshold = atoi(argv[2]);

    /* --- START Setup Signal Handlers  --- */

    /* --- END of Signal Setup --- */

    int r = fork();
    if (r == 0) {

        /* --- START Child Process Code Here --- */
        /* --- Do not modify the print statements. place them in your logic appropriately. --- */

        printf("Child: Sending heartbeat\n");

        /* --- END of Child Process Code --- */
    } else {
        /* --- START Parent Process Code Here --- */
        /* --- Do not modify the print statements. place them in your logic appropriately. --- */

        int missed_heartbeats = 0;
        printf("Parent: Heartbeat received. All is well.\n");
        printf("Parent: Missed a heartbeat! (Missed count: %d)\n", missed_heartbeats);
        printf("Parent: Missed %d heartbeats. Child is unresponsive. Terminating.\n", missed_heartbeats);

        /* --- END of Parent Process Code --- */
    }

    return 0;
}