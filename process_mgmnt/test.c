#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/wait.h>


int main()
{

	// this is a hello world for me
	int c_pid = fork();
	
	if( c_pid < 0 )
	{
		printf("child process creation failed\n" );
	}
	
	else if(c_pid == 0)
	{
		printf("I'm child process, id = %d\n",getpid());
		exit(0);
	}
	
	else if(c_pid > 0)
	{
		printf("I'm parent process id = %d\n",getpid());
		wait(NULL);
		printf("child reaped\n");
	}
	
	return(0);
}


