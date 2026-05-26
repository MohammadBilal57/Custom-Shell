#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_INPUT 1024
#define MAX_ARGS 64

// Banner
void printBanner()
{
    printf("\n**********************************************\n");
    printf("           ******** Bilal Shell ********\n");
    printf("**********************************************\n");
}

// Current Directory
void printDir()
{
    char cwd[1024];

    if (getcwd(cwd, sizeof(cwd)) == NULL)
    {
        perror("getcwd failed");
        return;
    }

    printf("\nMyDir: %s", cwd);
}

// Take User Input
void takeInput(char *input)
{
    printf("\n>>> ");

    if (fgets(input, MAX_INPUT, stdin) == NULL)
    {
        printf("\nExiting shell...\n");
        exit(0);
    }

    // Remove newline
    input[strcspn(input, "\n")] = 0;
}

// Parse Input
void parseInput(char *input, char **args)
{
    int i = 0;

    args[i] = strtok(input, " ");

    while (args[i] != NULL && i < MAX_ARGS - 1)
    {
        i++;
        args[i] = strtok(NULL, " ");
    }

    args[i] = NULL; // IMPORTANT
}

// Built-in Commands
int handleBuiltIn(char **args)
{

    if (args[0] == NULL)
        return 1;

    // exit
    if (strcmp(args[0], "exit") == 0)
    {
        printf("Exiting shell...\n");
        exit(0);
    }

    // cd
    if (strcmp(args[0], "cd") == 0)
    {

        if (args[1] == NULL)
        {
            printf("Expected argument for cd\n");
        }
        else
        {
            if (chdir(args[1]) != 0)
            {
                perror("cd failed");
            }
        }

        return 1;
    }

    // help
    if (strcmp(args[0], "help") == 0)
    {

        printf("\n===== SHELL HELP =====\n");
        printf("Built-in commands:\n");
        printf("  cd <directory>\n");
        printf("  exit\n");
        printf("  help\n");
        printf("\nSupports piping:\n");
        printf("  ls | grep txt\n");

        return 1;
    }

    return 0;
}

// Execute Normal Command
void executeCommand(char **args)
{

    pid_t pid = fork();

    // Fork failed
    if (pid < 0)
    {
        perror("Fork failed");
        return;
    }

    // Child process
    if (pid == 0)
    {

        if (execvp(args[0], args) < 0)
        {
            perror("Command failed");
        }

        exit(1);
    }

    // Parent process
    else
    {
        wait(NULL);
    }
}

// Execute Piped Commands
void executePiped(char **args1, char **args2)
{

    int pipefd[2];

    // Create pipe
    if (pipe(pipefd) < 0)
    {
        perror("Pipe failed");
        return;
    }

    pid_t p1 = fork();

    // Fork failed
    if (p1 < 0)
    {
        perror("Fork failed");
        return;
    }

    // First child
    if (p1 == 0)
    {

        dup2(pipefd[1], STDOUT_FILENO);

        close(pipefd[0]);
        close(pipefd[1]);

        execvp(args1[0], args1);

        perror("Pipe command 1 failed");
        exit(1);
    }

    pid_t p2 = fork();

    // Fork failed
    if (p2 < 0)
    {
        perror("Fork failed");
        return;
    }

    // Second child
    if (p2 == 0)
    {

        dup2(pipefd[0], STDIN_FILENO);

        close(pipefd[1]);
        close(pipefd[0]);

        execvp(args2[0], args2);

        perror("Pipe command 2 failed");
        exit(1);
    }

    // Parent closes pipe
    close(pipefd[0]);
    close(pipefd[1]);

    // Wait for children
    wait(NULL);
    wait(NULL);
}

// Detect Pipe
int parsePipe(char *input, char **left, char **right)
{

    char *pipePos = strchr(input, '|');

    if (!pipePos)
        return 0;

    *pipePos = '\0';
    pipePos++;

    while (*pipePos == ' ')
        pipePos++;

    *left = input;
    *right = pipePos;

    return 1;
}

// Main Function
int main()
{

    char input[MAX_INPUT];

    char *args1[MAX_ARGS];
    char *args2[MAX_ARGS];

    printBanner();

    while (1)
    {

        printDir();

        takeInput(input);

        // Ignore empty input
        if (strlen(input) == 0)
            continue;

        char *left;
        char *right;

        // Pipe command
        if (parsePipe(input, &left, &right))
        {

            parseInput(left, args1);
            parseInput(right, args2);

            executePiped(args1, args2);
        }

        // Normal command
        else
        {

            parseInput(input, args1);

            // Built-in commands
            if (handleBuiltIn(args1))
                continue;

            executeCommand(args1);
        }
    }

    return 0;
}