# uzh 🐚

**A minimal Unix shell written in C, built from scratch to understand what happens between pressing Enter and seeing output.**

![Language](https://img.shields.io/badge/language-C-00599C?logo=c&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20macOS-lightgrey)
![License](https://img.shields.io/badge/license-MIT-green)
![Status](https://img.shields.io/badge/status-in%20development-orange)

<!-- Add a demo GIF here (asciinema / vhs / peek): -->
<!-- ![uzh demo](assets/demo.gif) -->

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Getting Started](#getting-started)
- [Usage](#usage)
- [How It Works](#how-it-works)
- [Design Decisions](#design-decisions)
- [Project Structure](#project-structure)
- [Testing](#testing)
- [Roadmap](#roadmap)
- [Known Limitations](#known-limitations)
- [Contributing](#contributing)
- [Acknowledgements](#acknowledgements)
- [License](#license)
- [Author](#author)

---

## Overview

`uzh` is a small, readable command-line shell that implements the core loop every Unix shell is built on: **read, parse, execute, repeat**. It launches external programs, ships with a few built-in commands, and handles dynamic input of any length.

The source is heavily commented so it can double as a learning resource for anyone curious about systems programming, process creation and memory management in C.

## Features

- **Dynamic line reader:** reads input character by character and grows its buffer with `realloc`, so there is no fixed line-length limit
- **Tokenizer:** splits input into a `NULL`-terminated argument vector using `strtok`, with a dynamically growing token array
- **External program execution:** runs any program on your `PATH` via `fork()`, `execvp()` and `waitpid()`
- **Built-in commands:** `cd`, `help` and `exit`
- **Error handling:** checks every allocation and reports failures via `perror` / `stderr`
- **Clean EOF handling:** Ctrl-D on an empty prompt exits the shell, like bash

## Getting Started

### Requirements

- A C compiler (GCC or Clang)
- A POSIX system (Linux or macOS). Windows users can use WSL.

### Build

```bash
git clone https://github.com/UjjwalMishraa24/Uzh.git
cd Uzh
gcc -Wall -Wextra -o uzh uzh.c
```

### Run

```bash
./uzh
```

## Usage

Type a command and press Enter. Programs on your `PATH` run exactly as they would in any other shell.

```text
> ls -l
> pwd
> cd /tmp
> echo hello from uzh
hello from uzh
> help
Ujjwal Mishra's uzh
Type program names and arguments, and hit enter.
The following are built in:
  cd
  help
  exit
Use the man command for information on other programs.
> exit
```

### Built-in commands

| Command | Description |
|---------|-------------|
| `cd <dir>` | Change the shell's current working directory |
| `help` | Show usage info and list the built-ins |
| `exit` | Exit the shell (Ctrl-D on an empty line also works) |

## How It Works

Every shell is, at its core, a loop:

```text
        ┌──────────────────────────────────────────┐
        ▼                                          │
   print prompt ─► read line ─► split into args ─► execute ─┘
                                                   │
                                  ┌────────────────┴────────────────┐
                                  ▼                                 ▼
                            built-in command?                external program
                          (cd / help / exit, runs                (fork → execvp →
                           inside the shell itself)                   waitpid)
```

| Stage | Function | What it does |
|-------|----------|--------------|
| Loop | `uzh_loop()` | Prompts, then reads, parses, executes and frees until told to stop |
| Read | `uzh_read_line()` | Reads stdin with `getchar()`, reallocating the buffer as the line grows |
| Parse | `uzh_split_line()` | Tokenizes on whitespace into a `char **` ending in `NULL` |
| Dispatch | `uzh_execute()` | Runs a built-in if the command matches one, otherwise launches a program |
| Launch | `uzh_launch()` | `fork()`s a child that calls `execvp()`, while the parent waits with `waitpid()` |

### The fork / exec / wait model

1. `fork()` creates a copy of the shell process (the child).
2. The child calls `execvp()`, which **replaces** its image with the requested program.
3. The parent calls `waitpid()` and blocks until the child exits or is signalled.

## Design Decisions

**Why is `cd` a built-in?**
A child process can't change its parent's working directory. If `cd` were an external program, it would change its own directory and exit, leaving the shell exactly where it started. Commands that must modify the shell's own state (`cd`, `exit`) have to run inside the shell process.

**Why read with `getchar()` instead of `getline()`?**
`getline()` would be shorter, but the manual loop makes the buffer growth explicit, which is the point of a learning project.

**Why distinguish EOF from Enter?**
Enter yields a real `'\n'` and the next read waits for more input. EOF means stdin is permanently closed, so the next `getchar()` returns immediately. Treating EOF like an empty line makes the shell spin forever printing prompts. `uzh_read_line()` returns `NULL` on EOF with nothing typed, and the main loop exits.

**Memory management**
Every `malloc` / `realloc` result is checked, `realloc` results go through a temporary pointer, and each line and its token array are freed at the end of every loop iteration.

## Project Structure

```text
Uzh/
├── uzh.c        # the whole shell: loop, input, parsing, launching, built-ins
├── README.md
├── LICENSE
└── assets/      # screenshots / demo GIF
```

## Testing

There is no automated test suite yet. Manual checks:

```bash
# Build with warnings and sanitizers
gcc -Wall -Wextra -g -fsanitize=address,undefined -o uzh uzh.c
./uzh

# Or check for leaks with Valgrind
gcc -Wall -Wextra -g -o uzh uzh.c
valgrind --leak-check=full ./uzh
```

Things worth trying:

- An empty line (just Enter) should reprint the prompt
- A very long line (over 1024 characters) should work, which exercises the `realloc` path
- `cd` with no argument should print an error without crashing
- A nonexistent command should print a `uzh: ...` error and return to the prompt
- Ctrl-D on an empty prompt should exit cleanly

## Roadmap

- [x] Dynamic input buffer and tokenizer
- [x] `fork` / `exec` / `wait` process launching
- [x] Built-ins: `cd`, `help`, `exit`
- [x] Clean exit on Ctrl-D (EOF)
- [ ] Pipes (`|`)
- [ ] I/O redirection (`>`, `>>`, `<`)
- [ ] Background jobs (`&`)
- [ ] Signal handling (Ctrl-C interrupts the child, not the shell)
- [ ] Quoting and escaping (`"hello world"` as one argument)
- [ ] Environment variable expansion (`$HOME`)
- [ ] `cd` with no argument going to `$HOME`, and `cd -`
- [ ] Command history
- [ ] Automated tests

## Known Limitations

- Arguments are split on whitespace only: no quotes, escapes, globbing or variable expansion
- No pipes, redirection or job control yet
- Ctrl-C currently interrupts the shell itself rather than only the running child

## Contributing

This is primarily a personal learning project, but suggestions and bug reports are welcome. Open an issue, or fork the repo and send a pull request. Please keep changes small and readable, and build with `-Wall -Wextra` without new warnings.

## Acknowledgements

This project is based on Stephen Brennan's excellent tutorial [**Write a Shell in C**](https://brennan.io/2015/01/16/write-a-shell-in-c/). I rebuilt it in my own style, commented each step to make sure I understood it, and I'm extending it beyond the tutorial. Thank you, Stephen, for making systems programming so approachable.

## License

Released under the [MIT License](LICENSE).

## Author

**Ujjwal Mishra**
GitHub: [@UjjwalMishraa24](https://github.com/UjjwalMishraa24)
