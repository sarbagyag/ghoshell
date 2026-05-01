#include "ghoshell.h"
#include <sys/wait.h>

int execute(char **args) {
  if (args[0] == NULL) {
    return 0;
  }

  if (is_builtin(args)) {
    return run_builtin(args);
  }

  pid_t pid = fork();

  if (pid == -1) {
    perror("fork");
    return -1;
  }

  if (pid == 0) {
    execvp(args[0], args);
    perror(args[0]);
    exit(1);
  }

  int status;

  waitpid(pid, &status, 0);

  if (WIFEXITED(status)) {
    return WEXITSTATUS(status);
  }

  return -1;
}
