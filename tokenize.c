#include "tokenize.h"
#include <stddef.h>
char PIPE_TOKEN[] = "|";

enum state { OUTSIDE_WORD, IN_WORD, IN_QUOTES, IN_SINGLE_QUOTES };

/**
* Splits 'line' into tokens.
* spaces separate tokens, except when inside double quotes.
* tokens are rewritten in place.
* write will always be <= current, so a character won't be overwritten before it
is read.
* an unquoted pipe character '|' becomes PIPE_TOKEN.
*
 @param line Null-terminated command line to split into tokens.
 @param tokens output array: filled with pointer to each token.
 @param max_tokens Capacity of the tokens array.
 @return Number of tokens found, or -1 for an unclosed quote, or -2 for too many
tokens.
 */

int tokenize(char *line, char *tokens[], int max_tokens) {

	enum state current_state = OUTSIDE_WORD;
	char *start = NULL;
	char *current = line;
	char *write = NULL;
	int position = 0;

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
			} else if (*current == '\'') {
				start = current;
				write = current;
				current_state = IN_SINGLE_QUOTES;
				current++;
			} else if (*current == '|') {
				if (position >= max_tokens - 1) {
					return -2; // too many tokens
				}
				tokens[position++] = PIPE_TOKEN;
				current++;
			} else {
				start = current; // start points to the beginning of the token.
				write = current;
				*write = *current;
				current_state = IN_WORD;
				current++;
				write++;
			}
			break;

		case IN_WORD: // inside a token, not in quotes.
			if (*current == ' ' || *current == '\t') {
				if (position >= max_tokens - 1) {
					return -2;
				}
				*write = '\0';
				tokens[position++] = start;
				current_state = OUTSIDE_WORD;
				current++;
			} else if (*current == '|') {
				if (position >= max_tokens - 2) {
					return -2;
				}

				*write = '\0';
				tokens[position++] = start;
				tokens[position++] = PIPE_TOKEN;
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

		case IN_QUOTES: // Tokens allowed to contain spaces.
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

		case IN_SINGLE_QUOTES: // Characters are taken literally.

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
		if (position >= max_tokens - 1) {
			return -2;
		}
		*write = '\0';
		tokens[position++] = start;

	} else if (current_state == IN_QUOTES ||
			   current_state == IN_SINGLE_QUOTES) // Closing quote was not found.
	{
		return -1;
	}

	tokens[position] = NULL;
	return position; // returns number of tokens found.
}
