#include "editor.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define COMMAND_BUFFER_SIZE 8192
#define ERROR_BUFFER_SIZE 256

static char *trim_left(char *text)
{
    while (isspace((unsigned char)*text)) {
        text++;
    }
    return text;
}

static void trim_right(char *text)
{
    size_t length = strlen(text);

    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
}

static int command_equals(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0') {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right)) {
            return 0;
        }
        left++;
        right++;
    }
    return *left == '\0' && *right == '\0';
}

static int parse_line_number(char **arguments, size_t *line_number)
{
    char *end;
    unsigned long value;

    *arguments = trim_left(*arguments);
    if (**arguments == '\0' || **arguments == '-') {
        return 0;
    }

    errno = 0;
    value = strtoul(*arguments, &end, 10);
    if (errno == ERANGE || end == *arguments || value == 0 ||
        value > (unsigned long)SIZE_MAX ||
        (*end != '\0' && !isspace((unsigned char)*end))) {
        return 0;
    }

    *arguments = end;
    *line_number = (size_t)value;
    return 1;
}

static char *parse_text_argument(char *argument)
{
    argument = trim_left(argument);
    trim_right(argument);
    if (argument[0] == '"' && strlen(argument) >= 2 &&
        argument[strlen(argument) - 1] == '"') {
        argument[strlen(argument) - 1] = '\0';
        argument++;
    }
    return argument;
}

static char *parse_file_path(char *argument)
{
    size_t length;

    argument = parse_text_argument(argument);
    length = strlen(argument);
    if (length == 0) {
        return NULL;
    }
    return argument;
}

static void print_help(void)
{
    puts("Commands:");
    puts("  insert <line> <text>          Insert before a line (or at count + 1).");
    puts("  delete <line>                 Delete a line.");
    puts("  display                       Show the document with line numbers.");
    puts("  save <file>                   Save as a plain-text file.");
    puts("  load <file>                   Replace the document with a text file.");
    puts("  search <phrase>               Find exact, case-sensitive matches.");
    puts("  replace <old> => <new>        Replace all exact matches.");
    puts("  undo                          Undo the last insert, delete, or replace.");
    puts("  stats                         Show line and whitespace-separated word counts.");
    puts("  help                          Show this command list.");
    puts("  exit                          Quit the editor.");
    puts("");
    puts("Use quotes around a complete text or file argument when useful.");
    puts("For replace, separate the phrases with the exact delimiter ' => '.");
}

static void print_document(const Editor *editor)
{
    size_t index;

    if (editor_line_count(editor) == 0) {
        puts("The document is empty.");
        return;
    }

    for (index = 0; index < editor_line_count(editor); index++) {
        printf("%zu: %s\n", index + 1, editor_line_at(editor, index));
    }
}

static void report_status(EditorStatus status, const char *error)
{
    if (status != EDITOR_OK) {
        printf("Error: %s\n", error[0] == '\0' ? "The operation failed." : error);
    }
}

static void run_command(Editor *editor, char *input, int *should_exit)
{
    char *command;
    char *arguments;
    char error[ERROR_BUFFER_SIZE] = "";
    size_t line_number;
    EditorStatus status;

    input = trim_left(input);
    trim_right(input);
    command = input;
    while (*input != '\0' && !isspace((unsigned char)*input)) {
        input++;
    }
    if (*input != '\0') {
        *input++ = '\0';
    }
    arguments = trim_left(input);

    if (command[0] == '\0') {
        return;
    }
    if (command_equals(command, "help")) {
        print_help();
    } else if (command_equals(command, "display")) {
        print_document(editor);
    } else if (command_equals(command, "stats")) {
        printf("Lines: %zu\nWords: %zu\n",
               editor_line_count(editor), editor_word_count(editor));
    } else if (command_equals(command, "exit")) {
        *should_exit = 1;
    } else if (command_equals(command, "insert")) {
        char *text;

        if (!parse_line_number(&arguments, &line_number)) {
            puts("Error: Usage: insert <line> <text>");
            return;
        }
        text = parse_text_argument(arguments);
        status = editor_insert(editor, line_number, text, error, sizeof(error));
        if (status == EDITOR_OK) {
            printf("Inserted line %zu.\n", line_number);
        } else {
            report_status(status, error);
        }
    } else if (command_equals(command, "delete")) {
        if (!parse_line_number(&arguments, &line_number) ||
            *trim_left(arguments) != '\0') {
            puts("Error: Usage: delete <line>");
            return;
        }
        status = editor_delete(editor, line_number, error, sizeof(error));
        if (status == EDITOR_OK) {
            printf("Deleted line %zu.\n", line_number);
        } else {
            report_status(status, error);
        }
    } else if (command_equals(command, "save") ||
               command_equals(command, "load")) {
        char *path = parse_file_path(arguments);

        if (path == NULL) {
            puts("Error: A file path is required.");
            return;
        }
        if (command_equals(command, "save")) {
            status = editor_save(editor, path, error, sizeof(error));
        } else {
            status = editor_load(editor, path, error, sizeof(error));
        }
        if (status == EDITOR_OK) {
            printf("%s '%s'.\n",
                   command_equals(command, "save") ? "Saved" : "Loaded", path);
        } else {
            report_status(status, error);
        }
    } else if (command_equals(command, "search")) {
        char *phrase = parse_text_argument(arguments);
        size_t index;
        size_t matches = 0;

        if (phrase[0] == '\0') {
            puts("Error: Usage: search <phrase>");
            return;
        }
        for (index = 0; index < editor_line_count(editor); index++) {
            if (strstr(editor_line_at(editor, index), phrase) != NULL) {
                printf("Match on line %zu: %s\n", index + 1,
                       editor_line_at(editor, index));
                matches++;
            }
        }
        if (matches == 0) {
            printf("No matches found for \"%s\".\n", phrase);
        } else {
            printf("%zu matching line%s.\n", matches, matches == 1 ? "" : "s");
        }
    } else if (command_equals(command, "replace")) {
        char *separator = strstr(arguments, " => ");
        char *old_text;
        char *new_text;
        size_t replacements = 0;

        if (separator == NULL) {
            puts("Error: Usage: replace <old phrase> => <new phrase>");
            return;
        }
        *separator = '\0';
        old_text = parse_text_argument(arguments);
        new_text = parse_text_argument(separator + 4);
        status = editor_replace(editor, old_text, new_text, &replacements,
                                error, sizeof(error));
        if (status == EDITOR_OK) {
            printf("Replaced %zu occurrence%s.\n",
                   replacements, replacements == 1 ? "" : "s");
        } else {
            report_status(status, error);
        }
    } else if (command_equals(command, "undo")) {
        if (*arguments != '\0') {
            puts("Error: Usage: undo");
            return;
        }
        status = editor_undo(editor, error, sizeof(error));
        if (status == EDITOR_OK) {
            puts("Last edit undone.");
        } else {
            report_status(status, error);
        }
    } else {
        printf("Error: Unknown command '%s'. Type 'help' to see commands.\n", command);
    }
}

int main(void)
{
    Editor editor;
    char input[COMMAND_BUFFER_SIZE];
    int should_exit = 0;

    editor_init(&editor);
    puts("==================================");
    puts("         LINE EDITOR");
    puts("==================================");
    puts("Create, view, and edit a line-based text document.");
    puts("Type 'help' for commands. Enter text after the line number to preserve spaces.");

    while (!should_exit) {
        size_t length;

        printf("editor> ");
        fflush(stdout);
        if (fgets(input, sizeof(input), stdin) == NULL) {
            if (ferror(stdin)) {
                fputs("\nError: Unable to read command input.\n", stderr);
                editor_destroy(&editor);
                return EXIT_FAILURE;
            }
            putchar('\n');
            break;
        }

        length = strlen(input);
        if (length > 0 && input[length - 1] != '\n' && !feof(stdin)) {
            int character;
            while ((character = getchar()) != '\n' && character != EOF) {
                /* Discard the remainder of an overlong command. */
            }
            puts("Error: Command is too long; maximum input is 8191 characters.");
            continue;
        }
        if (length > 0 && input[length - 1] == '\n') {
            input[length - 1] = '\0';
        }
        run_command(&editor, input, &should_exit);
    }

    editor_destroy(&editor);
    puts("Goodbye.");
    return EXIT_SUCCESS;
}
