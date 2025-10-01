#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include <sys/wait.h> 


int main( int argc, char *args[] )
{
	
	int cpid = fork();
	
	if(cpid < 0)
		printf("execution failed\n");
	
	else if(cpid == 0)
	{
		printf("please wait, command is being executed\n\n");
		execvp( args[1] , &args[1] );
		exit(0);
	}
	
	else
	{
		printf("waiting for child to finish\n");
		wait(NULL);
		printf("done\n\n");
	
	}
	
	return 0;
	
	
}

