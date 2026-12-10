# Line Editor

A beginner-friendly terminal line editor written in C. It stores a text
document as numbered lines and supports editing, searching, replacement,
undoing the latest supported edit, and plain-text file input/output.

## Team Members

- Individual Project
- Team Size: 1

## Data Structure

The document uses a **dynamic array of strings** (`char **`). Each array entry
owns one line of text, and the array grows when necessary. This structure was
chosen because it is straightforward for beginners to understand and provides
direct access to a line by its number. Inserting and deleting require shifting
the later pointers, which is a clear trade-off for this small line-oriented
editor. A saved copy of the lines supports one-level undo for insert, delete,
and replace operations.

## Features

- Insert a line at any valid position; later lines shift down.
- Delete a line; later lines shift up.
- Display numbered lines, including a clear empty-document message.
- Save and load plain-text files; LF and CRLF are accepted while loading.
- Search case-sensitively for a phrase and report every matching line.
- Replace all non-overlapping occurrences of a phrase throughout the document.
- Undo the latest successful insert, delete, or replace.
- Count lines and whitespace-separated words.
- Validate commands and line numbers and report file and memory errors.

## Commands

```text
insert <line> <text>
delete <line>
display
save <file>
load <file>
search <phrase>
replace <old phrase> => <new phrase>
undo
stats
help
exit
```

Examples:

```text
insert 1 Welcome to my document
insert 2 This line contains several words.
search several words
replace Welcome => Hello
save "college portfolio.txt"
```

Commands are case-insensitive, but search and replace matching are
case-sensitive. File paths with spaces may be enclosed in double quotes.
Replace phrases must use the exact delimiter ` => `. See [HELP.md](HELP.md)
for the full syntax and examples.

## Requirements

- GCC or another C11 compiler
- A terminal or command prompt

## Compile and Run

From the project root, compile using the required command:

```sh
gcc -std=c11 -Wall -Wextra -Werror src/main.c src/editor.c -o line_editor
```

Run on Linux/macOS:

```sh
./line_editor
```

Run in Windows PowerShell:

```powershell
.\line_editor.exe
```

## Project Structure

```text
LineEditor/
|-- src/
|   |-- main.c
|   |-- editor.c
|   `-- editor.h
|-- tests/
|   |-- test_cases.md
|   `-- test_editor.c
|-- .gitignore
|-- HELP.md
`-- README.md
```

## Testing

The API test suite covers insertion and deletion at document boundaries and in
the middle, empty documents, invalid line numbers, replacement and its undo,
undoing inserts/deletes, word counts, save/load, final lines without a newline,
and file-load failure without data loss.

Compile and run the test suite from the project root:

```sh
gcc -std=c11 -Wall -Wextra -Werror tests/test_editor.c src/editor.c -o test_editor
./test_editor
```

The test cases and expected outcomes are listed in
[tests/test_cases.md](tests/test_cases.md). The project does not initialize Git
or configure a remote; it is ready to be added to a repository when desired.
