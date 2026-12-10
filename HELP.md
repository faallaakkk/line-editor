# Line Editor Help

Start the program and enter one command per line. Commands are case-insensitive.
Line numbers are 1-based. Text matching is exact and case-sensitive.

## Commands

### `insert <line> <text>`

Insert text before the specified line. Use a line number from `1` through the
current line count plus one. Inserting at `count + 1` appends to the document.
Spaces in the text are preserved after the command separator.

Example:

```text
insert 2 A line with spaces
```

### `delete <line>`

Delete the specified existing line. The lines below it shift up.

Example:

```text
delete 2
```

### `display`

Print every line prefixed by its 1-based line number. An empty document is
reported explicitly.

Example:

```text
display
```

### `save <file>`

Write the document to a plain-text file, with one newline-terminated line per
document line. Put a path containing spaces in double quotes.

Example:

```text
save "my notes.txt"
```

### `load <file>`

Read a plain-text file and replace the current document only if loading
succeeds. Blank lines are retained. LF and CRLF files are supported.

Example:

```text
load "my notes.txt"
```

### `search <phrase>`

Find every line containing the exact, case-sensitive phrase and print its line
number and contents. Search does not modify the document.

Example:

```text
search project notes
```

### `replace <old phrase> => <new phrase>`

Replace every non-overlapping occurrence of the old phrase across the document.
The exact separator is space, `=>`, space. The old phrase must not be empty.
The whole replace command is one undoable operation.

Example:

```text
replace draft => final version
```

### `undo`

Undo the latest successful insert, delete, or replace. Only one operation can
be undone; a successful undo consumes the undo state. Loading a file clears it.

Example:

```text
undo
```

### `stats`

Print the number of document lines and whitespace-separated words.

Example:

```text
stats
```

### `help`

Print the short command reference in the program.

Example:

```text
help
```

### `exit`

Close the editor. Unsaved changes are not written automatically.

Example:

```text
exit
```
