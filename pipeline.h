#ifndef PIPELINE_H
#define PIPELINE_H

#define MAX_COMMANDS 10 // Maximum number of commands in a pipeline
char ***split_by_pipes(char **tokens, int *num_commands);
int sheep_execute_pipeline(char ***commands, int num_commands);

#endif
