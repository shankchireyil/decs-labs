#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>

int main()
{
	
	printf("running ls command via c program\n");
	printf("running ls via execlp func\n"); 
	
	execlp("ls", "ls", "-l", (char *)NULL);
	return(0);


}
