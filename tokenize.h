// prevents the header from being processed multiple times.
#ifndef TOKENIZE_H // if TOKENIZE_H has NOT been defined yet
#define TOKENIZE_H //  then define it now

extern char PIPE_TOKEN[];

int tokenize(char *line, char *tokens[], int max_tokens);

#endif // end of the "if" block.