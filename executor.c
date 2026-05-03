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

  int status; // Just an integer variable, Empty for now, the OS will fill the
              // info on how the Child Exited, waitpid sets it.

  waitpid(pid, &status,
          0); // pid-> which child to wait for, &status->address of status, OS
              // writes exit info there, 0-> block until child finishes

  if (WIFEXITED(
          status)) { // Unpacking of the bits and asking, Did the child exit
                     // normally by calling exit()? Returns true if the child
                     // exit normally by calling exit, returns false if the
                     // child was killed by signals like SIGSEGV

    return WEXITSTATUS(status);
  }

  return -1;
}
