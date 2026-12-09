// prevents the header from being processes multiple times.
#ifndef TOKENIZE_H // if TOKENIZE_H has NOT been defined yet
#define TOKENIZE_H //  then define it now

extern char PIPE_TOKEN[];

int tokenize(char *line, char *tokens[],
			 int max_tokens); // Declaration of the tokenize function, and tells
							  // the other files this function exists.

#endif // end of the "if" block.
