#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>

int main()
{
	
	printf("running ls command via c program\n");
	printf("running ls via execl func\n");
	execl("/bin/ls","ls","-l",(char*)NULL);
	
	return(0);


}
