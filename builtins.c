#include "ghoshell.h"
#include <string.h>

static char *builtin_names[] = {"cd", "exit", "help", NULL};

int is_builtin(char **args) {
  for (int i = 0; builtin_names[i] != NULL; i++) {
    if (strcmp(args[0], builtin_names[i]) == 0) {
      return 1;
    }
  }
  return 0;
}

int run_builtin(char **args) {
  if (strcmp(args[0], "cd") == 0) {
    if (args[1] == NULL) {
      fprintf(stderr, "ghoshell: cd: missing argument\n");
      return 1;
    }
    if (chdir(args[1]) != 0) {
      perror("cd");
      return 1;
    }
    return 0;
  }

  if (strcmp(args[0], "exit") == 0) {
    exit(0);
  }

  if (strcmp(args[0], "help") == 0) {
    printf("ghoshell -a shell by sarbu\n");
    printf("builtins: cd, exit, help\n");
    return 0;
  }

  return 0;
}
