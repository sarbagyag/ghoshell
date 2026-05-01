#include "ghoshell.h"
#include <string.h>

char **parse_input(char *input) {
  char **args = malloc(MAX_ARGS * sizeof(char *));

  if (args == NULL) {
    perror("malloc");
    exit(1);
  }

  int i = 0;
  char *token;

  while ((token = strsep(&input, " \t\n")) != NULL) {
    if (*token == '\0')
      continue;
    if (i < MAX_ARGS - 1)
      args[i++] = token;
  }

  args[i] = NULL;
  return args;
}
