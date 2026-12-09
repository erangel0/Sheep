#include "tokenize.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

char PIPE_TOKEN[] = "|";

enum state { OUTSIDE_WORD, IN_WORD, IN_QUOTES, IN_SINGLE_QUOTES };

static void finish_token(char *start, char *write, bool was_quoted,
						 char *tokens[], int *position) {
	*write = '\0';
	if (!was_quoted && strcmp(start, "|") == 0) {
		tokens[*position] = PIPE_TOKEN; // real pipe
	} else {
		tokens[*position] = start; // ordinary token
	}
	(*position)++;
}

/**
* Splits 'line' into tokens.
* spaces separate tokens, except when inside double quotes.
* tokens are rewritten in place.
* write will always be <= current, so a character won't be overwritten before it
is read.
*
 @param line Null-terminated command line to split into tokens.
 @param tokens output array: filled with pointer to each token.
 @return Number of tokens found, or -1 if a quote was not closed.
 */

int tokenize(char *line, char *tokens[], int max_tokens) {

	enum state current_state = OUTSIDE_WORD;
	char *start = NULL;
	char *current = line;
	char *write = NULL;
	int position = 0;
	bool was_quoted = false;

	while (*current != '\0') // Until we reach the end of the string
	{

		switch (current_state) {

		case OUTSIDE_WORD: // We are not currently in a token
			if (*current == ' ' || *current == '\t') {
				current++;
			} else if (*current == '"') {
				start = current;
				write = current;
				current_state = IN_QUOTES;
				current++;
				was_quoted = true;
			} else if (*current == '\'') {
				start = current;
				write = current;
				current_state = IN_SINGLE_QUOTES;
				current++;
				was_quoted = true;
			} else {
				start = current; // start points to the beginning of the token.
				write = current;
				*write = *current;
				current_state = IN_WORD;
				current++;
				write++;
				was_quoted = false;
			}
			break;

		case IN_WORD: // inside a token, not in quotes.
			if (*current == ' ' || *current == '\t') {
				finish_token(start, write, was_quoted, tokens, &position);
				current_state = OUTSIDE_WORD;
				current++;
			} else if (*current == '"') {
				current_state = IN_QUOTES;
				current++;
			} else if (*current == '\'') {
				current_state = IN_SINGLE_QUOTES;
				current++;
			} else {
				*write = *current;
				write++;
				current++;
			}
			break;

		case IN_QUOTES: // inside double quotes, which can contain spaces.
			if (*current == '"') {
				current_state = IN_WORD;
				current++;
			}

			else {
				*write = *current;
				current++;
				write++;
			}
			break;

		case IN_SINGLE_QUOTES: // inside single quotes, characters are taken
							   // literally.

			if (*current == '\'') {
				current_state = IN_WORD;
				current++;
			}

			else {
				*write = *current;
				current++;
				write++;
			}
			break;
		}
	}

	if (current_state == IN_WORD) {
		finish_token(start, write, was_quoted, tokens, &position);
	} else if (current_state == IN_QUOTES ||
			   current_state ==
				   IN_SINGLE_QUOTES) // Closing quote was not found.
	{
		return -1;
	}

	tokens[position] = NULL;
	return position; // returns number of tokens found.
}
