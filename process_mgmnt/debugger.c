#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include <sys/wait.h> 


int main( int argc, char *args[] )
{
	
		printf("please wait, command is being executed\n\n");
		execvp( args[1] , &args[1] );
		perror("crashed:");
	
		return 0;
	
}

