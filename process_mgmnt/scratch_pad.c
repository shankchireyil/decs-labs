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

typedef struct 
{
    int backgPids[MAX_BACKG_PROCESS], parallelPids[MAX_BACKG_PROCESS];
    int backJobCount,parallelJobCount,backgFlag,serialFlag,parallelFlag;
} ProcessData;

void process_data_reset( ProcessData *ptr , int onlyFlags )
{   
    if(!onlyFlags)
    {
        memset(ptr->backgPids,0,sizeof(ptr->backgPids));
        memset(ptr->parallelPids,0,sizeof(ptr->parallelPids));
        ptr->backJobCount = 0;
        ptr->parallelJobCount = 0;
    }
    
    ptr->backgFlag = 0;
    ptr->serialFlag = 0;
    ptr->parallelFlag = 0;
}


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
        if(strcmp(tokens[i],"&&")==0)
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
        if(strcmp(tokens[i],"&&&")==0)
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

void run_builtin( char **tokens, ProcessData *ptr )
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
            cpid = ptr->backgPids[i];
            if(cpid>0)
                kill(cpid, SIGKILL);
        }
        clean_resources(tokens);
        exit(0);
    }
}

void run_external( char** tokens, ProcessData *ptr )
{

    int cpid = fork();
    int status;

    if(cpid < 0)
        perror("please try again\n");
    
    //child process code
    else if(cpid == 0)
    {
        if(ptr->backgFlag)
            setpgid(0,0);

        signal(SIGINT, SIG_DFL);
        execvp( tokens[0] , tokens );
        perror("execution failed");
        exit(1);
    }

    //parent process code
    else
    {
        if(ptr->backgFlag)
        {
            ptr->backgPids[ptr->backJobCount] = cpid;
            ptr->backJobCount++;
        }

        else if(ptr->parallelFlag)
        {
            ptr->parallelPids[ptr->parallelJobCount] = cpid;
            ptr->parallelJobCount++;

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

void try_reap_backgProcess(ProcessData *ptr)
{
    int n = MAX_BACKG_PROCESS;
    int pid, cpid, status, code;
    int temp[n],count=0;
    memset(temp,0,sizeof(temp));

    for(int i = 0;i<n;i++)
    {
        cpid = ptr->backgPids[i];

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

    memset(ptr->backgPids,0,sizeof(ptr->backgPids));
    for(int i=0;i<count;i++)
        ptr->backgPids[i] = temp[i];

    ptr->backJobCount = count;
}

void print_tokens(char** tokens)
{

    int i = 0;
    while(tokens[i] != NULL)
    {
        printf("%s ",tokens[i]);
        i++;
    }

    printf("\n\n");
}

void run_serial_process(char** tokens, ProcessData *processdata)
{
    int i = 0;
    char **ptr=tokens;
    char **sub_tokens;

    while(tokens[i] != NULL)
    {
        if(strcmp(tokens[i],"&&")==0)
        {
            tokens[i] = NULL;
            sub_tokens = split_tokens(ptr);
            run_external(sub_tokens,processdata);
            clean_resources(sub_tokens);
            i++;
            ptr = (tokens+i);
        }
        else
            i++;
    }
    sub_tokens = split_tokens(ptr);
    run_external(sub_tokens,processdata);
    clean_resources(sub_tokens);
}

void run_parallel_process(char** tokens, ProcessData *processdata)
{
    int i,n,pid,status,code;
    char **ptr=tokens;
    char **sub_tokens;

    i = 0;
    while(tokens[i] != NULL)
    {
        if(strcmp(tokens[i],"&&&")==0)
        {
            tokens[i] = NULL;
            sub_tokens = split_tokens(ptr);
            run_external(sub_tokens,processdata);
            clean_resources(sub_tokens);
            i++;
            ptr = (tokens+i);
        }
        else
            i++;
    }
    sub_tokens = split_tokens(ptr);
    run_external(sub_tokens,processdata);
    clean_resources(sub_tokens);

    n = processdata->parallelJobCount;
    while(1)
    {
        pid = waitpid(0, &status,WNOHANG);
        if(pid == -1)
            break;
        else if(pid == 0)
            continue;

        else if(WIFEXITED(status))
        {
            code = WEXITSTATUS(status);
            printf("child process %d exited with status %d\n",pid, code);   
        }

    }
    processdata->parallelJobCount = 0;
    memset(processdata->parallelPids,0,sizeof(processdata->parallelPids));
    return;
}

void read_line(char* ptr)
{
    memset(ptr, 0, MAX_INPUT_SIZE);
    printf("$ ");
    scanf("%[^\n]", ptr);
    getchar();
    ptr[strlen(ptr)] = '\n';//terminate with new line

}

void sigint_handler(int num)
{
    printf("\n");
}

int main(int argc, char* argv[]) 
{
    char line[MAX_INPUT_SIZE];            
    char **tokens;             
    ProcessData processdata;
    process_data_reset(&processdata , 0);

    // signal(SIGINT, SIG_IGN);
    signal(SIGINT, sigint_handler);

    while(1) 
    {           
        /* BEGIN: TAKING INPUT */
        
        read_line(line);
        tokens = tokenize(line);

        //dealing empty commands
        if(tokens[0]==NULL)
        {   
            try_reap_backgProcess(&processdata);
            process_data_reset(&processdata, 1);
            clean_resources(tokens);
            continue;
        }

        processdata.backgFlag    = is_background_process(tokens);
        processdata.serialFlag   = is_serial_process(tokens);
        processdata.parallelFlag = is_parallel_process(tokens);

        if(is_builtin(tokens[0]))
        {
            run_builtin(tokens,&processdata);
        }
        else
        {
            //todo : write sanity check code is code 
            //is some combination of serial, parallel, background
            if(processdata.serialFlag)
            {
                run_serial_process(tokens,&processdata);
            }
            else if(processdata.parallelFlag)
            {
                run_parallel_process(tokens,&processdata);
            }
            else
            {
                run_external(tokens, &processdata);
            }
        }

        try_reap_backgProcess(&processdata);
        process_data_reset(&processdata, 1);
        clean_resources(tokens); 

    }
    
    return 0;
}

