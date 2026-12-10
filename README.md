# sheep: A Unix Shell in C

A small command-line shell written in C. It started from Stephen Brennan's
Write a Shell in C tutorial, which I extended with my own tokenizer and pipeline support.

## Features

- Built-in commands: `cd`, `help`, `exit`
- Runs any program on your `PATH` using `fork`, `execvp`, and `waitpid`
- **Pipelines** of up to 10 commands: `ls | grep c | wc -l`, `ls|wc -l`
- **Custom tokenizer** (a small state machine) that handles:
- double quotes: `echo "hello world"`
- single quotes: `echo 'say "hi"'`
- quoted pipes stay normal arguments: `echo "a|b"`
- unmatched quotes are caught and reported
- Ctrl-D on an empty prompt exits cleanly
- Input is checked: lines with too many arguments, or more than 10 commands in a pipeline, give an error instead of overflowing a buffer

## Build and run

Requires `gcc` and `make` on Linux (or macOS)
On Windows, use WSL.

```bash
make
./sheep
```

Or compile by hand without `make`:

```bash
gcc -Wall -Wextra -g -o sheep main.c tokenize.c pipeline.c
```

## Cleaning up

To delete the compiled files (the `.o` files and the `sheep` executable), run:

```bash
make clean
```

You only need this to force a full rebuild or to tidy the folder. Run `make` again afterward to rebuild.

## Example session

```
>echo hello | wc -c
6
>echo one two three | wc -w
3
>echo "hello   world"
hello   world
>echo 'say "hi"'
say "hi"
>echo "a|b"
a|b
>echo "oops
sheep: unmatched quote
>ls |
sheep: syntax error near |
>exit
```

## Project structure

| File                        | Purpose                                                           |
| --------------------------- | ----------------------------------------------------------------- |
| `main.c`                    | Main loop, built-in commands, launching programs                  |
| `tokenize.c` / `tokenize.h` | Splits a line into tokens, handling quotes and marking real pipes |
| `pipeline.c` / `pipeline.h` | Splits tokens into commands and runs them connected by pipes      |
| `Makefile`                  | Build instructions                                                |
| `_clang-format`             | Code formatting rules (`clang-format -i *.c *.h`)                 |

## How it works

1. **Read** a line of input (from the keyboard, or piped in from a file or another program).
2. **Tokenize** it. A state machine walks the line once and rewrites it in place,
   removing quote characters and ending each token with `'\0'`. An unquoted `|` is
   recognized while scanning and stored as a special
   marker token. A `|` inside quotes is just an ordinary character.
3. **Split** the tokens on the special pipe marker into separate commands if the line contains a pipe.
4. **Run** the command(s), depending on what the line contains:
   - **Single command:** a built-in (`cd`, `exit`) runs inside the shell itself, because it has to change the shell's own state. Anything else is an external program, started with `fork` + `execvp`.
   - **Pipeline (`a | b | c`):** the shell creates a `pipe()` between each pair of commands, starts one child process per command, and uses `dup2()` to connect each command's output to the next command's input. It closes every unused pipe end so each reader sees end-of-file when the writer finishes.
5. **Wait** for all commands to finish, then show the prompt again.

## Testing

I tested by running the commands in the example session above, plus edge cases like
unmatched quotes, empty pipe segments (`ls |`), lines with too many arguments, and
Ctrl-D at the prompt. I also compiled with extra compiler warnings (`-Wall -Wextra`)
and with AddressSanitizer and UBSan, tools that catch memory bugs such as writing past
the end of an array while the program runs:

```bash
gcc -Wall -Wextra -g -fsanitize=address,undefined -o sheep main.c tokenize.c pipeline.c
```

## Known limitations

- At most 10 commands in a pipeline and 255 tokens per line
- No redirection (`<`, `>`), background jobs (`&`), variable expansion (`$HOME`),
  wildcards (`*.c`), backslash escapes, or command history
- Built-ins (`cd`, `help`, `exit`) do not work inside a pipeline
- Ctrl-C closes the shell (no signal handling yet)

## Possible next steps

- Command history
- Background jobs(`&`)
- Input and output redirection
- Run built-ins that produce output (like `help`) inside pipelines
- Signal handling so Ctrl-C stops only the running program
- `cd` with no argument going to `$HOME`

## Credits

Based on [Write a Shell in C](https://brennan.io/2015/01/16/write-a-shell-in-c) by Stephen Brennan.
