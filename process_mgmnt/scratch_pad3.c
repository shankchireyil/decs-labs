#include  <stdio.h>
#include  <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h> 
#include <signal.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64
#define MAX_BACKG_PROCESS 50

/* Splits the string by space and returns the array of tokens
*
*/

char **tokenize(char *line)
{
  char **tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
  char *token = (char *)malloc(MAX_TOKEN_SIZE * sizeof(char));
  int i, tokenIndex = 0, tokenNo = 0;

  for(i =0; i < strlen(line); i++)
  {

    char readChar = line[i];

    if (readChar == ' ' || readChar == '\n' || readChar == '\t')
    {
      token[tokenIndex] = '\0';
      if (tokenIndex != 0)
      {
        tokens[tokenNo] = (char*)malloc(MAX_TOKEN_SIZE*sizeof(char));
        strcpy(tokens[tokenNo++], token);
        tokenIndex = 0; 
      }
    } 
    else 
    {
      token[tokenIndex++] = readChar;
    }
  }
 
  free(token);
  tokens[tokenNo] = NULL ;
  return tokens;
}


int is_builtin( char *cmd )
{
    const char* builtins[] = {
    "cd", "exit", "export", "history", "pwd", "alias",
    "bg", "fg", "jobs", "kill", "read", "ulimit", "umask", "unset",
    "type", "wait", "shift", "test", "trap", "times", "true", "false", NULL };

    for(int i = 0; builtins[i] != NULL;i++)
    {
        if(strcmp(cmd,builtins[i]) == 0)
            return 1;   
    }
    
    return 0;
}


int is_serial_process(char** tokens)
{

    int i=0;
    while(tokens[i] != NULL)
    {
        if(strcmp(token[i],"&&")==0)
        {
            return 1;
        }
        i++;
    }

    return 0;

}


int is_parallel_process(char** tokens)
{
    int i=0;
    while(tokens[i] != NULL)
    {
        if(strcmp(token[i],"&&&")==0)
        {
            return 1;
        }
        i++;
    }

    return 0;


}


char** split_tokens(char** tokens)
{
    char** sub_tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
    int i = 0;

    while(tokens[i]!= NULL)
    {   
        sub_tokens[i] = (char*)malloc(MAX_TOKEN_SIZE*sizeof(char));
        strcpy(sub_tokens[i],tokens[i]);
        i++;
    }

    sub_tokens[i] = NULL;
    return sub_tokens;

}

void print_wd()
{
    char path[256];
    char *buffer;
    buffer = getcwd(path, sizeof(path));
    
    if (buffer == NULL) 
        perror("getcwd failed");
    else
      printf("printing current working dir\n%s\n", buffer);
    
    return;
}

void clean_resources(char** tokens)
{

    for(int i=0;tokens[i]!=NULL;i++)
            free(tokens[i]);
    free(tokens);
}

void run_builtin( char **tokens, int* backgPids )
{

    if(strcmp(tokens[0],"cd")==0)
    {
        if (chdir(tokens[1]) != 0) 
            perror("chdir failed");
    }

    else if(strcmp(tokens[0],"pwd")==0)
    {
        char path[1024];
        char *buffer;
        buffer = getcwd(path, 1024);
        printf("%s\n",buffer);
    }

    else if(strcmp(tokens[0],"exit")==0)
    {

        int n = MAX_BACKG_PROCESS;
        int cpid;
        for(int i=0;i<n;i++)
        {
            cpid = backgPids[i];
            if(cpid>0)
                kill(cpid, SIGKILL);
        }
        clean_resources(tokens);
        
        exit(0);
    }
}


void run_external( char** tokens, int backgFlag, int* backgPids, int* backgjobs )
{

    int cpid = fork();
    int status;

    if(cpid < 0)
        perror("please try again\n");
    
    //child process code
    else if(cpid == 0)
    {
        if(backgFlag)
            setpgid(0,0);

        


        execvp( tokens[0] , tokens );
        perror("execution failed");
        exit(1);
    }

    //parent process code
    else
    {
        if(backgFlag)
        {
            backgPids[(*backgjobs)++] = cpid;
        }

        else
        {
            waitpid(cpid,&status,0);
            if(WIFEXITED(status))
            {
                int code = WEXITSTATUS(status);
                printf("child process %d exited with status %d\n",cpid, code);   
            }
        }
        
    }
}

int is_background_process( char **tokens )
{

    int i = 0;

    while( tokens[i] != NULL )
        i++;

    if( strcmp(tokens[--i],"&") == 0)
    {
        tokens[i] = NULL;
        return 1;
    }
    else
        return 0;
}


void try_reap_backgProcess(int* backgPids, int* backgjobCount)
{
    int n = MAX_BACKG_PROCESS;
    int pid, cpid, status, code;
    int temp[n],count;
    memset(temp,0,sizeof(temp));
    count = 0;

    for(int i = 0;i<n;i++)
    {
        cpid = backgPids[i];

        if( cpid > 0 )
        {
            pid = waitpid(cpid, &status, WNOHANG);

            //background process exited
            if(pid == cpid)
            {
                if(WIFEXITED(status))
                {
                    code = WEXITSTATUS(status);
                    printf("background child process %d exited with status %d\n",cpid, code);   
                }
            }

            //background process still running
            else
            {
                temp[count] = cpid;
                count++;
            }
            
        }

    }

    memset(backgPids,0,n*sizeof(int));
    for(int i=0;i<count;i++)
        backgPids[i] = temp[i];

    *backgjobCount = count;
}

int main(int argc, char* argv[]) 
{
    char line[MAX_INPUT_SIZE];            
    char **tokens;              
    int code,backgFlag,backgjobs,pid;
    int backgPids[MAX_BACKG_PROCESS];

    backgjobs = 0; //count of background jobs
    memset(backgPids,0,sizeof(backgPids));

    while(1) 
    {           
        /* BEGIN: TAKING INPUT */
        memset(line, 0, sizeof(line));
        printf("$ ");
        scanf("%[^\n]", line);
        getchar();

        //printf("Command entered: %s\n", line);
        /* END: TAKING INPUT */

        line[strlen(line)] = '\n'; //terminate with new line
        tokens = tokenize(line);

        //dealing empty commands
        if(tokens[0]==NULL)
        {   
            try_reap_backgProcess(backgPids, &backgjobs);
            clean_resources(tokens);
            continue;
        }

        backgFlag = is_background_process(tokens);
        serialFlag = is_serial_process(tokens);
        parallelFlag = is_parallel_process(tokens);

        if(is_builtin(tokens[0]))
            run_builtin(tokens,backgPids);
        else
        {
            //todo : write sanity check code is code 
            //is some combination of serial, parallel, background
            run_external(tokens, backgFlag, backgPids, &backgjobs);
        }

        try_reap_backgProcess(backgPids, &backgjobs);
       
        // Freeing the allocated memory 
        clean_resources(tokens);

    }
    
    return 0;
}

