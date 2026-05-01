#ifndef GHOSHELL_H
#define GHOSHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_INPUT 1024
#define MAX_ARGS 64

// parser.c
char **parse_input(char *input);

// executor.c
int execute(char **args);

// builtins.c
int is_builtin(char **args);
int run_builtin(char **args);

#endif
