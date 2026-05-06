# 🐚 myshell — Custom Unix Shell in C

A fully functional Unix shell built from scratch in C, supporting pipes, I/O redirection, background processes, signal handling, and persistent command history.

---

## ✨ Features

| Feature | Example |
|---|---|
| External commands | `ls -la`, `date`, `cat` |
| Multi-stage pipes | `ls \| grep .c \| wc -l` |
| Output redirect | `echo hello > file.txt` |
| Append redirect | `echo world >> file.txt` |
| Input redirect | `wc -l < file.txt` |
| Background jobs | `sleep 10 &` |
| Signal handling | Ctrl-C won't kill the shell |
| Command history | `history` (saved across sessions) |
| Environment vars | `export NAME=VALUE`, `unset NAME` |
| `$VAR` expansion | `echo $HOME` |
| Colored prompt | `user@host:~/path$` |

---

## 📁 Project Structure

```
myshell/
├── shell.h       ← shared declarations, structs, macros
├── main.c        ← REPL loop (Read → Eval → Print → Loop)
├── parser.c      ← tokenizer + pipeline builder
├── builtins.c    ← cd, pwd, exit, help, history, env, export...
├── executor.c    ← fork/exec, pipes, I/O redirection, background
├── history.c     ← in-memory + persistent history (~/.myshell_history)
├── utils.c       ← colored prompt, string helpers
└── Makefile
```

---

## 🛠️ Build & Run

### Prerequisites
```bash
# Fedora / AlmaLinux / RHEL
sudo dnf install gcc make -y

# Ubuntu / Debian / WSL
sudo apt install gcc make -y
```

### Compile
```bash
git clone https://github.com/Muskan22717/myshell.git
cd myshell
make
```

### Run
```bash
./myshell
```

### Debug build (AddressSanitizer)
```bash
make debug
```

### Clean
```bash
make clean
```

---

## 💡 Built-in Commands

```
cd [DIR]              Change current directory (supports ~, -)
pwd                   Print working directory
echo [args...]        Print arguments (supports $VAR)
export NAME=VALUE     Set environment variable
unset NAME            Remove environment variable
env                   List all environment variables
history               Show command history
help                  Show all built-in commands
clear                 Clear the terminal
exit [CODE]           Exit the shell
```

---

## 🔬 How It Works

### REPL Loop
```
User Input → tokenize → build Pipeline → execute → repeat
```

### Fork + Exec Pattern
```c
pid_t pid = fork();      // clone the process
if (pid == 0) {
    execvp(cmd, args);   // child becomes the new program
    exit(127);           // only reached if command not found
}
waitpid(pid, &status, 0); // parent waits for child
```

### Pipes: `ls | grep .c | wc -l`
```
ls          grep .c       wc -l
stdout ──► stdin         
           stdout ──►    stdin
```
Each command is a child process. Anonymous pipes (`pipe()`) connect stdout of one to stdin of the next. Parent closes all pipe ends after forking so children see EOF correctly.

### I/O Redirection
```c
// cmd > file
dup2(open("file", O_WRONLY|O_CREAT|O_TRUNC, 0644), STDOUT_FILENO);

// cmd < file  
dup2(open("file", O_RDONLY), STDIN_FILENO);
```

---

## 🧪 Test Cases

```bash
# Basic
pwd
ls -la
echo hello world

# Pipes
ls | wc -l
ls -la | grep .c | wc -l
cat /etc/passwd | grep root

# Redirection
printf "hello\n" > test.txt
cat test.txt
printf "world\n" >> test.txt
wc -l < test.txt

# Background
sleep 5 &
ls   # prompt returns immediately

# Built-ins
cd /tmp && pwd && cd ~
export MY_VAR=hello
echo $MY_VAR
history
```

---

## 🎯 Concepts Demonstrated

- **Process management** — `fork()`, `execvp()`, `waitpid()`
- **Inter-process communication** — anonymous pipes (`pipe()`, `dup2()`)
- **File I/O** — redirection using `open()`, `dup2()`
- **Signal handling** — `SIGINT`, `SIGQUIT`, `SIGTSTP`, `SIGCHLD`
- **Memory management** — dynamic allocation, no leaks
- **Modular C design** — 6 source files, clean separation of concerns

---

## 👩‍💻 Author

**Muskan** — B.Tech ECE, DCRUST Murthal (2026)  
GitHub: [@Muskan22717](https://github.com/Muskan22717)
