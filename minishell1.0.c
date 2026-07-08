#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

void miniShell_loop(void);
char *miniShell_read_line(void);
char **miniShell_split_line(char *line);
int miniShell_execute(char **args);
void print_help(void);

//group related variables together under one name
// Command mapping structure
typedef struct {
    const char *custom_cmd;
    const char *actual_cmd;
    const char *description;
} CommandMapping;

// Command mapping table
//which maps the standered commands with the custom cmmands of our shell
//here we are displying the coustom command
//the standered bash command
//and a help definition of the command
CommandMapping cmd_map[] = {
    {"display", "ls", "List directory contents"},
    {"show", "cat", "Display file contents"},
    {"find", "grep", "Search for patterns in files"},
    {"move", "mv", "Move or rename files"},
    {"copy", "cp", "Copy files"},
    {"remove", "rm", "Remove files"},
    {"makefolder", "mkdir", "Create a directory"},
    {"changefolder", "cd", "Change directory"},
    {"whereami", "pwd", "Print working directory"},
    {"exit", "exit", "Exit the shell"},
    {"help", "help", "Show this help message"},
    {NULL, NULL, NULL} // End marker to stop processing
};

// first we need to create the main loop which will iterate through all user input
// why loop? cause when opening a shell the first thing we see is shellName> ... (waiting for the user to input)
// every time we clcik Enter it displayies the same thing shellName> ... 
// which means that the shell is waiting for the user input
//now how to show case this in C? 
// in the main method we call a loop method that will loop thorugh every user input
int main(int argc, char **argv) {
    //method tht will display command message to user
    miniShell_loop();
}

//help method to disply the available commands
void print_help() {
    printf("miniShell - Custom Command Mappings:\n");
    printf("-----------------------------------\n");
    printf("Format: [Custom Command] -> [Standard Command]: Description\n\n");
    
    for (int i = 0; cmd_map[i].custom_cmd != NULL; i++) {
        printf("%-15s -> %-10s: %s\n",  
               cmd_map[i].custom_cmd, 
               cmd_map[i].actual_cmd, 
               cmd_map[i].description);
    }
    printf("\n");
}


void miniShell_loop(){
    //start with defining the maximum lenght for both the user input
    //and the maximum number of arguments to a command
    #define max_lenght 1024
    #define max_args 64
    //storing the input from the user in an Array
    //the input line have a lenght size of 1024 which is defined erlayer
    char *inLine;
    //array of the strings allowed
    char **args;
    //Status
    int status;

    //do while to get user input then check it out
    do{
        printf("mini$hell> ");
        inLine = miniShell_read_line();
        args = miniShell_split_line(inLine);
        status = miniShell_execute(args);
        
        //emptying the varabiles for new user input
        free(inLine);
        free(args);

        //the status will tell if the process should stop or not
    }while(status);
}

//method to read the user typed input
//first we have to define a buffer to save the user input
#define reading_Buffer 1024
//this will return a pointer to a string // beacuse the pointer variable is stored in the stack section
//we can not modify the data the pointer is pointing on cause its just pointer
char *miniShell_read_line(){
    int bufferSize = reading_Buffer; //creating a varible with the size of 1024
    int position = 0; //pointing to the first index
    char *buffer = malloc(sizeof(char) * bufferSize); //تخصيص مكان//allocates memeory to the buffer
    int c; //store each chracter

    //check if the memory allocated to buffer
    if(!buffer){
        fprintf(stderr, "mini$hell: buffer allocation error\n");
        exit(EXIT_FAILURE);
    }

    while(1){
        c = getchar();

        //if the user Entered \n or EOF(Ctrl+D)
        //then the shell will return a new line and add 0 to the buffer
        if(c == EOF || c == '\n'){
            buffer[position] = '\0';//terminate the string
            return buffer;
        }
            //if the user Entered a character then the shell addit to the buffer
            //and increment the position to the next character
            buffer[position] = c;
            position++;

        if(position >= bufferSize){
            bufferSize += reading_Buffer;
            buffer = realloc(buffer, bufferSize);
            //if buffer is empty display error message
            if(!buffer){
                fprintf(stderr, "mini$hell: allocation buffer size error");
                exit(EXIT_FAILURE);
            }
        }
    }
}


#define max_args 64 //max of 64 words
//we can use a strtock() function that can split the argment into substrings
char **miniShell_split_line(char *line) {
    int buffer = max_args, position = 0;
    char **tokens = malloc(buffer * sizeof(char*));

    if(!tokens) {
        fprintf(stderr, "mini$hell: allocation error\n");
        exit(EXIT_FAILURE);
    }

    char *token = strtok(line, " ");

    while(token != NULL) {
        tokens[position++] = token;
        token = strtok(NULL, " ");
    }

     //add a null to the end of the array
    tokens[position ] =NULL;
    //return the tokens/ splited argments/user command 
    return tokens;
}

//create a childe process to take the command and processes it(independent while shell waits for the return)
// shells do not run the typed commands directily it assignes them to a child process
//thats beacuse the shell will change it functionality of being a shell and become the command users typed
int miniShell_execute(char **args) {
    if(args[0] == NULL) {
        return 1;//will stop the loop
    }
    
    // Check if the user entered help command first
    if(strcmp(args[0], "help") == 0) {
        print_help();
        return 1;
    }
    
    if(strcmp(args[0], "exit") == 0) {
        return 0;
    }
// display --> ls 
    // Map custom commands to actual commands
    char *actual_command = NULL;
    //itreate throught the map we defined earlier
    for (int i = 0; cmd_map[i].custom_cmd != NULL; i++) {
        //compare the user input with the map array
        //if the user command match the mapArray command
        //then we assigne the standered bash command to the varible actual_command
        if (strcmp(args[0], cmd_map[i].custom_cmd) == 0) {
            actual_command = strdup(cmd_map[i].actual_cmd);
            break;
        }
    }
    
    // If we found a mapping, replace the command with the bash command
    if (actual_command != NULL) {
        args[0] = actual_command;
    }

    //check the cd
    if(strcmp(args[0], "cd") == 0) {
        if(args[1] == NULL) {
            fprintf(stderr, "mini$hell: expected argument to \"cd\"\n");
        } else {
            if(chdir(args[1]) != 0) {
                perror("mini$hell");
            }
        }
        return 1;
    }
// display | grep .c
    // ==== Piping ====
    int has_pipe = 0;
    int pipe_index = -1;
    for(int i =0; args[i] != NULL; i++) {
        if(strcmp(args[i], "|") == 0) {
            has_pipe = 1;
            pipe_index = i;
            args[i] = NULL;
            break;
        }
    }

    if(has_pipe) {
        int pipefd[2];//create a pipe
        if(pipe(pipefd) == -1) {
            perror("mini$hell: pipe");
            return 1;
        } 

        // ===  Pipe left side  ===
        pid_t pid1 = fork();
        if (pid1 == 0) {
            //execute the left side of the |
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[0]);
            close(pipefd[1]);
            
            execvp(args[0], args);//run the command
            perror("mini$hell");
            exit(EXIT_FAILURE);
        }

        // ===  Right side of the Pipe  ===
        pid_t pid2 = fork();
        if (pid2 == 0) {
            //execute the right side of the |
            dup2(pipefd[0], STDIN_FILENO);
            close(pipefd[1]);
            close(pipefd[0]);
            
            //reads the data from the left side of the |
            execvp(args[pipe_index + 1], &args[pipe_index + 1]);
            perror("mini$hell");
            exit(EXIT_FAILURE);
        }

        close(pipefd[0]);
        close(pipefd[1]);
        waitpid(pid1, NULL, 0);
        waitpid(pid2, NULL, 0);
        return 1;
    }

    // ==== Redirections ===
    int input_fd = -1;
    int output_fd = -1;

    //checks if the user typed the file name or not
    for(int i = 0; args[i] != NULL; i++) {
        if(strcmp(args[i], "<") == 0) {
            if(args[i+1] == NULL) {
                fprintf(stderr, "mini$hell: syntax error: expected input file\n");
                return 1;         
            }

            input_fd = open(args[i+1], O_RDONLY);
            if (input_fd < 0) {
                perror("mini$hell");
                return 1;
            }
            args[i] = NULL;
        } else if (strcmp(args[i], ">") == 0) {
            if(args[i+1] == NULL) {
                fprintf(stderr, "mini$hell: syntax error: expected input file\n");
                return 1;         
            }
             //opeing file to write on it
            //O_WRONLY ~ write only
            //O_CREAT ~ create file if not exits
            //O_TRUNC ~ erase file if exists
            //0644 ~ file permissions
            //the next index after the > symbol is the file name ~ args[i+1]
            output_fd = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (output_fd < 0) {
                perror("mini$hell");
                return 1;
            }
            args[i] = NULL;
        }
    }

    // === Execute the commands ===
    pid_t pid = fork();//create a child process
    if(pid == 0) {
        if (input_fd != -1) {
            dup2(input_fd, STDIN_FILENO);//read the input form a file not from user keyboard
            close(input_fd);
        }

        if (output_fd != -1) {
            dup2(output_fd, STDOUT_FILENO);//redirect output to a file instead of the terminal
            close(output_fd);
        }
        
        execvp(args[0], args);
        perror("mini$hell");
        exit(EXIT_FAILURE);// error
    } else if (pid < 0) {
        perror("mini$hell");    
    } else {
        int status;
        waitpid(pid, &status, 0);
    }
    return 1;
}