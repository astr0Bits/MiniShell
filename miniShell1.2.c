#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

#define HISTORY_SIZE 10
#define READING_BUFFER 1024
#define MAX_ARGS 64

typedef struct {
    const char *custom_cmd;
    const char *actual_cmd;
    const char *description;
} CommandMapping;

CommandMapping cmd_map[] = {
    {"display",    "ls",    "List directory contents"},
    {"show",       "cat",   "Display file contents"},
    {"find",       "grep",  "Search for patterns in files"},
    {"move",       "mv",    "Move or rename files"},
    {"copy",       "cp",    "Copy files"},
    {"remove",     "rm",    "Remove files"},
    {"makefolder", "mkdir", "Create a directory"},
    {"changefolder","cd",   "Change directory"},
    {"whereami",   "pwd",   "Print working directory"},
    {"exit",       "exit",  "Exit the shell"},
    {"help",       "help",  "Show this help message"},
    {"history",    "history","Show last 10 commands"},
    {NULL, NULL, NULL}
};

char *history[HISTORY_SIZE];
int history_count = 0;

void add_to_history(const char *line) {
    if (!line || line[0] == '\0') return;
    if (history_count == HISTORY_SIZE) {
        free(history[0]);
        for (int i = 0; i < HISTORY_SIZE - 1; i++) history[i] = history[i + 1];
        history_count--;
    }
    history[history_count++] = strdup(line);
}

void print_history(void) {
    if (history_count == 0) {
        printf("mini$hell: no commands in history yet.\n");
        return;
    }
    printf("Command History:\n----------------\n");
    for (int i = 0; i < history_count; i++) printf("  %2d  %s\n", i + 1, history[i]);
    printf("\n");
}

void print_help(void) {
    printf("\nmini$hell – Available Commands\n================================\n");
    printf("%-15s  %-12s  %s\n", "Custom", "Bash", "Description");
    printf("%-15s  %-12s  %s\n", "------", "----", "-----------");
    for (int i = 0; cmd_map[i].custom_cmd != NULL; i++) {
        printf("%-15s  %-12s  %s\n", cmd_map[i].custom_cmd, cmd_map[i].actual_cmd, cmd_map[i].description);
    }
    printf("\nExtra features:\n  Piping        : cmd1 | cmd2\n  Redirect in   : cmd < file\n  Redirect out  : cmd > file\n  History       : history\n\n");
}

char *miniShell_read_line(void) {
    int bufferSize = READING_BUFFER, position = 0, c;
    char *buffer = malloc(sizeof(char) * bufferSize);
    if (!buffer) { fprintf(stderr, "mini$hell: allocation failed.\n"); exit(EXIT_FAILURE); }

    while (1) {
        c = getchar();
        if (c == EOF || c == '\n') { buffer[position] = '\0'; return buffer; }
        buffer[position++] = (char)c;
        if (position >= bufferSize) {
            bufferSize += READING_BUFFER;
            buffer = realloc(buffer, bufferSize);
            if (!buffer) { fprintf(stderr, "mini$hell: re-allocation failed.\n"); exit(EXIT_FAILURE); }
        }
    }
}

char **miniShell_split_line(char *line) {
    int position = 0;
    char **tokens = malloc(MAX_ARGS * sizeof(char *));
    if (!tokens) { fprintf(stderr, "mini$hell: allocation failed.\n"); exit(EXIT_FAILURE); }

    char *token = strtok(line, " \t");
    while (token != NULL) {
        tokens[position++] = token;
        if (position >= MAX_ARGS - 1) { fprintf(stderr, "mini$hell: too many arguments.\n"); break; }
        token = strtok(NULL, " \t");
    }
    tokens[position] = NULL;
    return tokens;
}

// Translates custom aliases (e.g., "display" -> "ls")
void translate_cmd(char **args) {
    if (!args || !args[0]) return;
    for (int i = 0; cmd_map[i].custom_cmd != NULL; i++) {
        if (strcmp(args[0], cmd_map[i].custom_cmd) == 0) {
            args[0] = (char *)cmd_map[i].actual_cmd;
            break;
        }
    }
}

// Helper to handle standard input/output redirection (< and >)
void handle_redirection(char **args) {
    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], "<") == 0) {
            if (args[i + 1]) {
                int fd = open(args[i + 1], O_RDONLY);
                if (fd >= 0) { dup2(fd, STDIN_FILENO); close(fd); } else perror("mini$hell");
            }
            args[i] = NULL;
        } else if (strcmp(args[i], ">") == 0) {
            if (args[i + 1]) {
                int fd = open(args[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd >= 0) { dup2(fd, STDOUT_FILENO); close(fd); } else perror("mini$hell");
            }
            args[i] = NULL;
        }
    }
}

int miniShell_execute(char **args) {
    if (args[0] == NULL) return 1;
    if (strcmp(args[0], "help") == 0) { print_help(); return 1; }
    if (strcmp(args[0], "exit") == 0) { printf("Goodbye!\n"); return 0; }
    if (strcmp(args[0], "history") == 0) { print_history(); return 1; }

    translate_cmd(args);

    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) fprintf(stderr, "mini$hell: 'cd' needs a directory name.\n");
        else if (chdir(args[1]) != 0) fprintf(stderr, "mini$hell: cd: '%s': No such directory.\n", args[1]);
        return 1;
    }

    // Check for a single pipe point
    int pipe_index = -1;
    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], "|") == 0) { pipe_index = i; break; }
    }

    if (pipe_index == -1) {
        // Simple Single Command execution
        pid_t pid = fork();
        if (pid == 0) {
            handle_redirection(args);
            execvp(args[0], args);
            fprintf(stderr, "mini$hell: command not found: %s\n", args[0]);
            exit(EXIT_FAILURE);
        } else if (pid < 0) perror("mini$hell: fork failed");
        else waitpid(pid, NULL, 0);
    } else {
        // Single Pipe Pipeline execution (cmd1 | cmd2)
        args[pipe_index] = NULL;
        char **args1 = args;
        char **args2 = &args[pipe_index + 1];
        translate_cmd(args2);

        int pipefd[2];
        if (pipe(pipefd) == -1) { perror("mini$hell: pipe failed"); return 1; }

        pid_t pid1 = fork();
        if (pid1 == 0) {
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[0]); close(pipefd[1]);
            handle_redirection(args1);
            execvp(args1[0], args1);
            exit(EXIT_FAILURE);
        }

        pid_t pid2 = fork();
        if (pid2 == 0) {
            dup2(pipefd[0], STDIN_FILENO);
            close(pipefd[0]); close(pipefd[1]);
            handle_redirection(args2);
            execvp(args2[0], args2);
            exit(EXIT_FAILURE);
        }

        close(pipefd[0]); close(pipefd[1]);
        waitpid(pid1, NULL, 0);
        waitpid(pid2, NULL, 0);
    }
    return 1;
}

void miniShell_loop(void) {
    char *inLine, **args;
    int status;
    do {
        printf("mini$hell> ");
        fflush(stdout);
        inLine = miniShell_read_line();
        add_to_history(inLine);
        args = miniShell_split_line(inLine);
        status = miniShell_execute(args);
        free(inLine); free(args);
    } while (status);
}

int main(int argc, char **argv) {
    for (int i = 0; i < HISTORY_SIZE; i++) history[i] = NULL;
    printf("Welcome to mini$hell!  Type 'help' for commands, 'exit' to quit.\n\n");
    miniShell_loop();
    return 0;
}