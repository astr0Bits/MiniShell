# mini$hell

A lightweight Unix shell written in C, built to explore how command-line interpreters work under the hood — process creation, inter-process communication, and file-descriptor manipulation — using core system calls like `fork()`, `execvp()`, `pipe()`, and `dup2()`.

This repo contains two iterations of the project:

- **`minishell1.0.c`** — the first working version: basic execution, piping, redirection, and custom command mapping.
- **`miniShell1.2.c`** — a refactored, cleaner version with added `history` support, more robust redirection handling, and a `help` menu.

## Features

| Feature | 1.0 | 1.2 |
|---|---|---|
| Basic command execution | ✅ | ✅ |
| Built-in `cd` | ✅ | ✅ |
| Built-in `exit` | ✅ | ✅ |
| Built-in `help` | ✅ | ✅ |
| Custom command aliases (`display` → `ls`, etc.) | ✅ | ✅ |
| Output redirection (`>`) | ✅ | ✅ |
| Input redirection (`<`) | ✅ | ✅ |
| Single pipe (`cmd1 \| cmd2`) | ✅ | ✅ |
| Command history (last 10) | ❌ | ✅ |
| Refactored redirection handling | ❌ | ✅ |

### Custom Command Mappings

mini$hell maps friendly custom commands to their standard Unix equivalents:

| Custom | Bash | Description |
|---|---|---|
| `display` | `ls` | List directory contents |
| `show` | `cat` | Display file contents |
| `find` | `grep` | Search for patterns in files |
| `move` | `mv` | Move or rename files |
| `copy` | `cp` | Copy files |
| `remove` | `rm` | Remove files |
| `makefolder` | `mkdir` | Create a directory |
| `changefolder` | `cd` | Change directory |
| `whereami` | `pwd` | Print working directory |
| `exit` | `exit` | Exit the shell |
| `help` | `help` | Show the help message |
| `history` | `history` | Show last 10 commands (1.2 only) |

## How It Works

mini$hell follows the classic **REPL** (Read–Evaluate–Print–Loop) architecture:

1. **Read** — `miniShell_read_line()` reads a line of input using a dynamically growing buffer (starts at 1024 bytes, doubles via `realloc()` as needed).
2. **Evaluate** — `miniShell_split_line()` tokenizes the input on spaces/tabs using `strtok()` into a NULL-terminated argument array.
3. **Execute** — `miniShell_execute()` handles built-ins directly in the parent process, or forks a child process and calls `execvp()` for external commands.
4. **Loop** — the cycle repeats until the user types `exit`.

### Process Management

Each external command runs in its own child process via `fork()` + `execvp()`, while the parent shell process waits with `waitpid()`. Built-ins like `cd` execute directly in the shell process, since a child process cannot change the parent's working directory.

### Piping

A single pipe (`cmd1 | cmd2`) is implemented with `pipe()` to create a communication channel between two child processes, with `dup2()` redirecting `stdout`/`stdin` accordingly.

### I/O Redirection

- `cmd > file` — redirects `stdout` to a file (`O_WRONLY | O_CREAT | O_TRUNC`)
- `cmd < file` — redirects `stdin` from a file (`O_RDONLY`)

Both use `open()` and `dup2()` before `execvp()` is called in the child process.

## Building and Running

```bash
# Version 1.0
gcc minishell1.0.c -o minishell1.0
./minishell1.0

# Version 1.2
gcc miniShell1.2.c -o minishell1.2
./minishell1.2
```

## Example Usage

```
mini$hell> help
mini$hell> display
mini$hell> show README.md
mini$hell> display | find .c
mini$hell> whereami > out.txt
mini$hell> history
mini$hell> exit
```

## Known Limitations

- No signal handling (`Ctrl+C` terminates the whole shell, not just the running command)
- No background job execution (`&`) or job control (`jobs`, `fg`, `bg`)
- Only supports a single pipe per command line (no multi-stage pipelines)
- No environment variable expansion (`$HOME`, `export`, etc.)
- No command aliasing beyond the built-in custom command map
- No append redirection (`>>`) or stderr redirection (`2>`)
- Input buffer limited to 1024 bytes at allocation (grows dynamically, but has no hard ceiling protection)

## Future Enhancements

- Signal handling for `SIGINT`/`SIGTSTP`
- Background process execution with `&`
- Multi-stage pipelines (`cmd1 | cmd2 | cmd3`)
- Environment variable expansion
- Append (`>>`) and stderr (`2>`) redirection
- Configuration file support (`~/.miniShellrc`)
- Command aliasing

## Background

Built as a final project for **CSC308 – Operating Systems**, Abu Dhabi University, to gain hands-on experience with Unix system calls and process management concepts.

## Author

**Dalal**

## References

- [Linux `fork(2)` manual page](https://man7.org/linux/man-pages/man2/fork.2.html)
- [Linux `exec(3)` manual page](https://man7.org/linux/man-pages/man3/exec.3.html)
- [Linux `pipe(2)` manual page](https://man7.org/linux/man-pages/man2/pipe.2.html)
- [Linux `dup(2)` manual page](https://man7.org/linux/man-pages/man2/dup.2.html)
- W. R. Stevens and S. A. Rago, *Advanced Programming in the UNIX Environment*, 3rd ed., 2013.
- A. Silberschatz, P. Galvin, G. Gagne, *Operating System Concepts*, 10th ed., 2018.
