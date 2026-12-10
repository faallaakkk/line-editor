# Test Cases

The API tests are implemented in `tests/test_editor.c`. Run them from the project
root with:

```sh
gcc -std=c11 -Wall -Wextra -Werror tests/test_editor.c src/editor.c -o test_editor
./test_editor
```

| Test | Expected result |
|---|---|
| Insert at the beginning, middle, and end | Lines appear at the requested 1-based positions; later lines shift down. |
| Delete the beginning, middle, and end lines | The requested line is removed; later lines shift up. |
| Display an empty document | The CLI prints `The document is empty.` |
| Save and load a document | Saved lines load in the same order; a final line without a newline is retained. |
| Search for an existing phrase | CLI lists every line containing the exact case-sensitive phrase. |
| Search for a missing phrase | CLI reports that no matches were found. |
| Find and replace | Every non-overlapping occurrence on every line is replaced. |
| Undo insert, delete, and replace | One undo restores the document state from immediately before the most recent supported edit. |
| Invalid line numbers | Insert/delete report an error and preserve the document. |
| Invalid command | CLI reports an unknown command and continues running. |
| Empty document and invalid file | Empty-document state is supported; an unreadable file reports an error without replacing the current document. |
| Binary file input | A file containing a NUL byte is rejected without replacing the current document. |
| Word count | Words are counted as whitespace-separated sequences across all lines. |

The API suite was run with the command above during project verification. CLI
behavior is also exercised using scripted commands; see the completion report
for the cases actually run.
