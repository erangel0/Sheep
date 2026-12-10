#include "pipeline.h"
#include "tokenize.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// function declarations for builtin shell commands.
int sheep_cd(char **args);
int sheep_help(char **args);
int sheep_exit(char **args);

// list of builtin commands, followed by their corresponding functions.
char *builtin_str[] = {"cd", "help", "exit"};

// the corresponding functions.
int (*builtin_func[])(char **) = {&sheep_cd, &sheep_help, &sheep_exit};

// each pointer is 8bytes. So 24 / 8 = 3. Lets us know how much builtin commands
// there are.
int sheep_num_builtins(void) { return sizeof(builtin_str) / sizeof(char *); }

/**
 @brief Builtin command: change directory.
 @param args List of args. args[0] is "cd". args[1] is the directory.
 @return Always returns 1, to continue executing.
 */
int sheep_cd(char **args) {
	if (args[1] == NULL) {
		fprintf(stderr, "sheep: expected argument to \"cd\"\n");
	} else {
		if (chdir(args[1]) != 0) {
			perror("sheep");
		}
	}
	return 1;
}

/**
 @brief Builtin command: print help
 @param args List of args. Not examined.
 @return Always returns 1, to continue executing.
 */
int sheep_help(char **args) {
	(void)args;
	int i;
	printf("This is Sheep\n");
	printf("Type the program names and arguments, and hit enter.\n");
	printf("the following are built in:\n");

	for (i = 0; i < sheep_num_builtins(); i++) {
		printf(" %s\n", builtin_str[i]);
	}

	printf("use the man command for information on other programs. \n");
	return 1;
}

/**
 @brief Builtin command: exit
 @param args List of args. Not examined.
 @return Always returns 0, to terminate execution.
 */
int sheep_exit(char **args) {
	(void)args;
	return 0;
}

/**
 @brief Launch a program and wait for it to terminate.
 @param args Null terminated list of arguments (including program).
 @return Always returns 1, to continue execution.
 */
int sheep_launch(char **args) {
	pid_t pid;
	int status = 0;

	pid = fork();
	if (pid == 0) {
		// Child process
		if (execvp(args[0], args) == -1) {
			perror("sheep");
		}
		_exit(EXIT_FAILURE);
	} else if (pid < 0) {
		// Error forking
		perror("sheep");
	} else {
		// Parent process
		do {
			waitpid(pid, &status, WUNTRACED);
			// Wait until the child has exited or is terminated by a signal.
		} while (!WIFEXITED(status) && !WIFSIGNALED(status));
	}

	return 1;
}

/**
 @brief Execute shell built-in or launch program.
 @param args Null terminated list of arguments.
 @return 1 if the shell should continue running, 0 if it should terminate
 */
int sheep_execute(char **args) {
	int i;

	if (args[0] == NULL) {
		// An empty command was entered.
		return 1;
	}

	// Checking if the line contains a pipe.
	int num_commands;
	char ***commands = split_by_pipes(args, &num_commands);

	if (num_commands == 0) {
		free(commands); // error handled by split_by_pipes
		return 1;
	}

	if (num_commands > 1) {
		int result = sheep_execute_pipeline(commands, num_commands);
		free(commands);
		return result;
	}

	// no pipe found
	free(commands);

	for (i = 0; i < sheep_num_builtins(); i++) {
		if (strcmp(args[0], builtin_str[i]) == 0) {
			return (*builtin_func[i])(args);
		}
	}
	// If not internal cmd run sheep_launch
	return sheep_launch(args);
}

#define SHEEP_RL_BUFSIZE 1024
/**
 @brief Read a line of input from stdin.
 @return The line from stdin and returns NULL at the end of input.
 */
char *sheep_read_line(void) {
	int bufsize = SHEEP_RL_BUFSIZE;
	int position = 0;
	// dynamically allocates a block of memory
	char *buffer = malloc(sizeof(char) * bufsize);
	int c;

	if (!buffer) {
		fprintf(stderr, "sheep: allocation error\n");
		exit(EXIT_FAILURE);
	}

	while (1) {
		// Read a character
		c = getchar();

		// If we hit EOF at the start of the line, return NULL.
		if (c == EOF && position == 0) {
			free(buffer);
			return NULL;
		}

		// If we hit EOF, replace it with a null character and return.
		if (c == EOF || c == '\n') {
			buffer[position] = '\0';
			return buffer;
		} else {
			buffer[position] = c;
		}
		position++;

		// If we have exceeded the buffer, reallocate.
		if (position >= bufsize) {
			bufsize += SHEEP_RL_BUFSIZE;
			char *tmp = realloc(buffer, bufsize);
			// if realloc fails, it returns NULL and the original buffer stays
			// untouched. So we check if tmp is NULL before assigning it to
			// buffer.
			if (!tmp) {
				fprintf(stderr, "sheep: allocation error\n");
				free(buffer);
				exit(EXIT_FAILURE);
			}
			buffer = tmp;
		}
	}
}

#define SHEEP_TOK_BUFSIZE 256
/**
 @brief Split a line into tokens.
 @param line Null-terminated command line to split into tokens.
 @return Null-terminated array of tokens.
 */
char **sheep_split_line(char *line) {
	char **tokens = malloc(SHEEP_TOK_BUFSIZE * sizeof(char *));

	if (!tokens) {
		fprintf(stderr, "sheep: allocation error\n");
		exit(EXIT_FAILURE);
	}

	// Splits 'line' into tokens
	int token_count = tokenize(line, tokens, SHEEP_TOK_BUFSIZE);
	if (token_count == -1) {
		fprintf(stderr, "sheep: unmatched quote\n");
		tokens[0] = NULL; // treat as empty command
	} else if (token_count == -2) {
		fprintf(stderr, "sheep: too many arguments\n");
		tokens[0] = NULL;
	}
	return tokens;
}

/**
 @brief Loop getting input and executing it.
 */
void sheep_loop(void) {
	char *line;
	char **args;
	int status;

	do {
		printf(">");
		line = sheep_read_line();
		if (line == NULL) {
			printf("\n");
			break; // EOF reached, exit the loop
		}
		args = sheep_split_line(line);
		status = sheep_execute(args);

		free(line);
		free(args);
	} while (status);
}

/**
 @brief Main entry point
 @param argc Argument count.
 @param argv Argument Vector.
 @return status code
 */
int main(int argc, char **argv) {
	(void)argc;
	(void)argv;
	// Load config files if any.

	// Run command loop.
	sheep_loop();

	// Perform any shutdown/cleanup.

	return EXIT_SUCCESS;
}
