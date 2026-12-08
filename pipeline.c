#include "pipeline.h"
#include "tokenize.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/**
 @brief Split tokens into separate commands at each PIPE_TOKEN.
 @param tokens Token array; each pipe is replaced with NULL.
 @param num_commands Output: number of commands found (0 on error).
 @return Array of pointers to the start of each command.
 */

char ***split_by_pipes(char **tokens, int *num_commands) {
	char ***commands = malloc(MAX_COMMANDS * sizeof(char **));
	if (!commands) {
		fprintf(stderr, "sheep: allocation error\n");
		exit(EXIT_FAILURE);
	}

	int command_count = 1;
	commands[0] = tokens;

	for (int i = 0; tokens[i] != NULL; i++) {
		if (tokens[i] == PIPE_TOKEN) {
			if (command_count >= MAX_COMMANDS) {
				fprintf(stderr, "sheep: too many pipes\n");
				*num_commands = 0; // handled by caller.
				return commands;
			}
			tokens[i] = NULL;
			commands[command_count++] = &tokens[i + 1];
		}
	}
	*num_commands = command_count;
	return commands;
}

/**
 @brief Run a pipeline of commands, connecting each one's stdout to the next
 one's stdin, and wait for all of them to finish.
 @param commands Array of commands, each a NULL-terminated argument list.
 @param num_commands Number of commands in the pipeline.
 @return Always returns 1, to continue executing.
 */

int sheep_execute_pipeline(char ***commands, int num_commands) {
	// Validate first: no empty segments
	for (int i = 0; i < num_commands; i++) {
		if (commands[i][0] == NULL) {
			fprintf(stderr, "sheep: syntax error near |\n");
			return 1;
		}
	}

	pid_t pids[MAX_COMMANDS];
	int launched = 0;
	int prev_read =
		-1; // file descriptor for the read end of the previous pipe.
	int pipefd[2];

	for (int i = 0; i < num_commands; i++) {
		int last = (i == num_commands - 1);

		if (!last && pipe(pipefd) == -1) {
			perror("sheep");
			break;
		}

		pid_t pid = fork();
		if (pid == 0) // Child process successfully created.
		{
			// Child: wire up stdin/stdout, close every pipe fd, then exec
			if (prev_read != -1) {
				dup2(prev_read, STDIN_FILENO); // redirect stdin to read end of
											   // previous pipe.
				close(prev_read);
			}
			if (!last) {
				dup2(pipefd[1], STDOUT_FILENO); // redirect stdout to write end
												// of current pipe.
				close(pipefd[0]);
				close(pipefd[1]);
			}
			execvp(commands[i][0], commands[i]);
			perror("sheep");
			_exit(EXIT_FAILURE);
		} else if (pid < 0) // fork failed
		{
			perror("sheep: fork");
			if (!last) {
				close(pipefd[0]);
				close(pipefd[1]);
			}
			break;
		}

		pids[launched++] = pid; // keep track of child processes.

		// Parent: close what it no longer needs
		if (prev_read != -1)
			close(prev_read);
		prev_read = -1;
		if (!last) {
			close(pipefd[1]);
			prev_read = pipefd[0];
		}
	}

	if (prev_read !=
		-1) // close the last read end of the pipe if it is still open.
		close(prev_read);
	for (int i = 0; i < launched; i++) {
		waitpid(pids[i], NULL, 0);
	}
	return 1;
}