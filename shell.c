#include "ghoshell.h"
#include <stdio.h>

static void print_prompt(void) {
  printf("ghoshell> ");
  fflush(stdout);
}

int main(void) {
  char input[MAX_INPUT];

  while (1) {
    print_prompt();

    if (fgets(input, MAX_INPUT, stdin) == NULL) {
      printf("/n");
      break;
    }

    char **args = parse_input(input);

    if (args[0] != NULL) {
      execute(args);
    }

    free(args);
  }

  return 0;
}
