# ghoshell

A minimal Unix shell written in C to understand how shells actually work at the system level.

---

## Mental Model: What Happens When You Type a Command

```
You type: ls -la /tmp
              │
              ▼
      ┌───────────────┐
      │   shell.c     │  ← the REPL loop (Read-Eval-Print Loop)
      │   main()      │    fgets() blocks waiting for your input
      └──────┬────────┘
             │  raw string: "ls -la /tmp\n"
             ▼
      ┌───────────────┐
      │   parser.c    │  ← splits the string into tokens
      │  parse_input()│    strsep() cuts on spaces/tabs/newlines
      └──────┬────────┘
             │  char *args[] = {"ls", "-la", "/tmp", NULL}
             ▼
      ┌───────────────┐
      │  executor.c   │  ← decides HOW to run it
      │   execute()   │
      └──────┬────────┘
             │
      ┌──────┴──────────────────┐
      │                         │
      ▼                         ▼
 is_builtin()?              NOT builtin
      │                         │
      ▼                         ▼
 ┌──────────────┐        fork() — splits process in two
 │  builtins.c  │               │
 │  run_builtin()│        ┌─────┴──────┐
 │  (no fork)   │        │            │
 └──────────────┘    pid == 0    pid > 0
                     (child)     (parent)
                         │            │
                         ▼            ▼
                    execvp()     waitpid()
                    replaces     blocks until
                    child with   child finishes
                    ls program
```

---

## File-by-File Breakdown

### `ghoshell.h` — The Shared Contract

Every `.c` file includes this. It does three things:

```c
#define MAX_INPUT 1024   // max characters per command line
#define MAX_ARGS  64     // max tokens after parsing

char **parse_input(char *input);   // declared here, defined in parser.c
int    execute(char **args);       // declared here, defined in executor.c
int    is_builtin(char **args);    // declared here, defined in builtins.c
int    run_builtin(char **args);   // declared here, defined in builtins.c
```

It also pulls in all the system headers that every file needs (`stdio.h`, `stdlib.h`, `string.h`, `unistd.h`, `sys/wait.h`) so you don't repeat them everywhere.

---

### `shell.c` — The REPL Loop

```c
while (1) {
    print_prompt();               // print "ghoshell> "
    fgets(input, MAX_INPUT, stdin); // block and read one line
    char **args = parse_input(input);
    if (args[0] != NULL)
        execute(args);
    free(args);
}
```

This is the heartbeat of the shell. It loops forever:
1. **R**ead — `fgets` waits for the user to press Enter
2. **E**val — `parse_input` + `execute` do the work
3. **P**rint — the next prompt appears
4. **L**oop — repeat

`fgets` returns `NULL` on EOF (Ctrl+D), which is the only way to exit without the `exit` builtin.

---

### `parser.c` — Tokenizer

```c
char **args = malloc(MAX_ARGS * sizeof(char *));
while ((token = strsep(&input, " \t\n")) != NULL) {
    if (*token == '\0') continue;   // skip empty tokens (double spaces)
    args[i++] = token;
}
args[i] = NULL;   // NULL sentinel — execvp requires this
```

`strsep` is destructive: it writes `\0` bytes directly into the input string wherever it finds a delimiter, and advances the pointer. The tokens it returns are just pointers into that same buffer — no extra copies.

The `NULL` terminator at the end is not optional. `execvp` walks the array until it hits `NULL` to know where args end.

---

### `executor.c` — The fork/exec Heart

This is where the OS-level magic happens.

```c
pid_t pid = fork();
```

`fork()` clones the entire current process — memory, file descriptors, everything. After this call, **two processes are running the same code**. The only difference is the return value:

| Return value | Who gets it | What it means |
|---|---|---|
| `0` | child process | "I am the new copy" |
| `> 0` | parent process | "I just created child with this PID" |
| `-1` | parent only | fork failed (out of memory, etc.) |

```c
if (pid == 0) {          // child
    execvp(args[0], args);
    perror(args[0]);     // only reached if execvp fails
    exit(1);
}
```

`execvp` **replaces** the child process's memory image with a new program. It:
- Searches `PATH` for `args[0]` (the `p` in `execvp`)
- Passes `args` as `argv` to the new program (the `v` = vector/array)
- Never returns on success — the child is now `ls` (or whatever you ran)
- Returns `-1` only on failure (program not found, no permission, etc.)

```c
waitpid(pid, &status, 0);   // parent blocks here
```

The parent waits for the child to finish. Without this, the child becomes a zombie process (finished but not cleaned up). `WIFEXITED(status)` checks if it exited normally, and `WEXITSTATUS(status)` extracts the exit code.

---

### `builtins.c` — Commands That Can't Fork

Some commands **must** run inside the shell process itself, not in a child:

- **`cd`** — changes the working directory. If you `fork()` first, only the child's directory changes. The parent (the shell) stays where it was. `chdir()` must run in the shell process directly.
- **`exit`** — terminates the shell. Calling `exit()` in a child would just kill the child, not the shell.
- **`help`** — just prints text, but kept as a builtin for consistency.

`is_builtin()` checks the command name against a `NULL`-terminated list of strings. If it matches, `execute()` calls `run_builtin()` instead of `fork()`.

---

## Data Flow: End to End

```
stdin
  │
  │  "ls -la /tmp\n"
  ▼
fgets()                         shell.c:15
  │
  │  char input[1024] = "ls -la /tmp\n"
  ▼
parse_input(input)              parser.c:4
  │  strsep mutates input buffer in place
  │  returns heap-allocated array of pointers into that buffer
  │
  │  args = ["ls", "-la", "/tmp", NULL]
  ▼
execute(args)                   executor.c:4
  │
  ├── is_builtin(args)? → NO
  │
  ├── fork()
  │     ├── child:  execvp("ls", ["ls", "-la", "/tmp", NULL])
  │     │             kernel loads /bin/ls, replaces child memory
  │     │             ls runs, prints output to stdout, exits 0
  │     │
  │     └── parent: waitpid(child_pid, &status, 0)
  │                   blocks until child exits
  │                   harvests exit code via WEXITSTATUS
  │
  └── returns exit code to main()

free(args)                      shell.c:26
  │  frees the pointer array (NOT the strings — they lived in input[])
  ▼
next iteration → print_prompt()
```

---

## Why Builtins Don't Fork

```
Shell process (PID 42)
│  cwd: /home/user
│
├── fork() → child (PID 99)
│     │  cwd: /home/user   ← copy of parent's cwd
│     │
│     └── chdir("/tmp")    ← changes cwd of PID 99 only
│           PID 99 exits
│
└── still running (PID 42)
      cwd: /home/user      ← UNCHANGED — fork isolated it
```

This is why `cd` is always a builtin in every shell. The process tree enforces it.

---

## Build System

```
Makefile
  │
  ├── clang -Wall -Wextra -pedantic -g -fsanitize=address
  │         │                          │  └── AddressSanitizer: catches
  │         │                          │       buffer overflows, use-after-free
  │         │                          └── debug symbols for gdb/lldb
  │         └── strict warnings treated as guidance
  │
  ├── Pattern rule: %.o : %.c
  │     compiles each .c to .o independently
  │     only recompiles files that changed
  │
  └── Link: shell.o + parser.o + executor.o + builtins.o → ghoshell
```

```bash
make          # build
make clean    # remove .o files and binary
./ghoshell    # run
```

---

## Key System Calls Reference

| Call | Where used | What it does |
|---|---|---|
| `fgets(buf, n, stdin)` | shell.c | reads up to n-1 chars, stops at newline, null-terminates |
| `malloc(n)` | parser.c | allocates n bytes on the heap; you must free() it |
| `strsep(&ptr, delim)` | parser.c | destructively tokenizes a string |
| `fork()` | executor.c | clones the process; returns twice |
| `execvp(file, argv)` | executor.c | replaces process image; searches PATH |
| `waitpid(pid, &st, 0)` | executor.c | blocks until child exits; collects exit status |
| `WIFEXITED(status)` | executor.c | true if child exited normally (not killed by signal) |
| `WEXITSTATUS(status)` | executor.c | extracts the exit code (0–255) |
| `chdir(path)` | builtins.c | changes cwd of the calling process |
| `exit(code)` | builtins.c | terminates the calling process immediately |

---

## Project Structure

```
ghoshell/
├── ghoshell.h    shared types, constants, and function declarations
├── shell.c       REPL loop — entry point
├── parser.c      string → token array
├── executor.c    fork/exec/wait for external commands
├── builtins.c    cd, exit, help — run in-process
└── Makefile      build rules
```
