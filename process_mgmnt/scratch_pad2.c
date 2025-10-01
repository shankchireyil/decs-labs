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

/*
void clean_resources(char** tokens)
{

    for(int i=0;tokens[i]!=NULL;i++)
            free(tokens[i]);
    free(tokens);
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

void print_tokens(char** tokens)
{

    int i = 0;
    while(tokens[i] != NULL)
    {
        printf("%s ", tokens[i]);
        i++;
    }
    printf("\n");
}


int main()
{

    char* str_arr[] = {"shan","muhammed","&&","is","in",
                       "iit b", "&&", "here","comes", "other",NULL};
    char **temp;
    char **ptr = str_arr;
    int i = 0;

    while(str_arr[i] != NULL)
    {

        if(strcmp(str_arr[i],"&&")==0)
        {
            str_arr[i] = NULL;
            temp = split_tokens(ptr);
            print_tokens(temp);
            clean_resources(temp);
            i++;
            ptr = (str_arr + i);
        }
        else
        {
            i++;
        }

    }
    temp = split_tokens(ptr);
    print_tokens(temp);
    clean_resources(temp);

}

*/

    
/*
int main()
{
    char* str_arr[] = {"shan","muhammed","&&","is","in",
                       "iit b", "&&", "here","comes", "other",NULL};

    char* temp[1024];
    char** ptr = str_arr;

    int i=0;

    while(str_arr[i] != NULL)
    {

        if( (strcmp(str_arr[i],"&&")==0) || (str_arr[i]==NULL))
        {
            str_arr[i]=NULL;
            print_sub(ptr);
            i++;
            ptr = (str_arr+i);
        }

        else
        {
            i++;
        }

    }

    print_sub(ptr);



    return 0;
}

*/

typedef struct 
{
    int backgPids[100], parallelPids[100];
    int backJobCount;
    
} ProcessData;


void util(ProcessData* ptr)
{

    ptr->backJobCount += 10;
    return;
}


int main()
{   

    ProcessData pro;
    ProcessData* ptr = &pro;

    ptr->backJobCount = 5;

    printf("%d\n",ptr->backJobCount );
    util(&pro);

    printf("%d\n",ptr->backJobCount );
    return 0;
}


