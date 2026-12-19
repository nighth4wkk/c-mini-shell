# Custom Linux Mini-Shell

A lightweight command shell for Linux written in C.
It serves as a basic, functional, and original shell.

## Functional code:

* **Executing external commands**: creating child processes via `fork()` and replacing the process context using `execvp()`.
* **Signals**: ignoring `Ctrl+C` in the parent process, which prevents the program from exiting and allows the default shell behavior to be preserved within child processes.
* **Pipes**: connecting commands using `pipe()` and redirecting streams with `dup2()`.
* **Redirection**: support for `>` and `>>` redirection operators.
* **Logging**: recording command history, along with timestamps, to a hidden file named `~/.myshell_logs`.

## Mini-shell functionality:

* **External commands**: all standard commands.
* **Built-in commands**:
* `cd` – standard directory change, with support for `cd -` and `cd ~`. 
* `pwd` – print the current working directory. 
* `exit` – terminate the shell (the program itself).
* **Redirection and pipes**: supports redirection (`>` and `>>`) as well as pipes (`|`). Note that the current implementation is limited to a maximum of one pipe or redirection per command.

## Technology stack

* **Language**: C


## Build and execution

The `gcc` compiler is required for building:

```bash
gcc shell.c -o mini-shell
./mini-shell
```
