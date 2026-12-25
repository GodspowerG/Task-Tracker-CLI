# Task Tracker CLI

A C++20 command-line tool for keeping a task list between terminal sessions. Add a task, mark it done or delete it by ID.

## Build and try it

Open PowerShell in a fresh copy of the project with no existing task list. Use a version of g++ that supports C++20.

```powershell
g++ -std=c++20 -Wall -Wextra main.cpp -o task.exe
.\task.exe add "Review resume"
.\task.exe add "Practice C++"
.\task.exe mark-done 2
.\task.exe list
```

Expected output from the list command:

```text
[1] Review resume (todo)
[2] Practice C++ (done)
```

Try deleting the first task and adding another.

```powershell
.\task.exe delete 1
.\task.exe add "Read API documentation"
.\task.exe list
```

The remaining IDs are 2 and 3. The program assigns one more than the largest current ID. Counting tasks would give the new task ID 2, which is already taken. Deleted IDs can be reused if the largest ID is removed.

On Linux or macOS, build with `g++ -std=c++20 main.cpp -o task` and use `./task` for the same commands. The included CMake project builds an executable named `TaskTracker`.

## How storage works

Each command reads `tasks.txt` in the current working directory into a vector. Successful changes rewrite the file. Each line stores `id|description|status`. Use one command at a time and quote descriptions containing spaces. Blank descriptions, line breaks and the pipe character are rejected.

A missing file means an empty list. If a file contains duplicate IDs or malformed records, the program stops before writing. Back up the file and correct the affected lines before retrying.

## Run the tests

The Python 3 standard library test suite runs the compiled program in temporary directories. It covers first use, persistence, deletion gaps, invalid commands, malformed data and unsorted records with Windows line endings.

- Windows: `py -3 test_cli.py .\task.exe`
- Linux or macOS: `python3 test_cli.py ./task`
