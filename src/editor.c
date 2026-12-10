#include "editor.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void set_error(char *error, size_t error_size, const char *format, ...)
{
    va_list arguments;

    if (error == NULL || error_size == 0) {
        return;
    }

    va_start(arguments, format);
    (void)vsnprintf(error, error_size, format, arguments);
    va_end(arguments);
}

static char *duplicate_string(const char *text)
{
    size_t length = strlen(text);
    char *copy = malloc(length + 1);

    if (copy != NULL) {
        memcpy(copy, text, length + 1);
    }
    return copy;
}

static void free_lines(char **lines, size_t count)
{
    size_t index;

    for (index = 0; index < count; index++) {
        free(lines[index]);
    }
    free(lines);
}

static EditorStatus copy_lines(const Editor *editor, char ***copy_out,
                               char *error, size_t error_size)
{
    char **copy = NULL;
    size_t index;

    if (editor->count > 0) {
        copy = malloc(editor->count * sizeof(*copy));
        if (copy == NULL) {
            set_error(error, error_size, "Not enough memory to save undo state.");
            return EDITOR_MEMORY_ERROR;
        }

        for (index = 0; index < editor->count; index++) {
            copy[index] = duplicate_string(editor->lines[index]);
            if (copy[index] == NULL) {
                free_lines(copy, index);
                set_error(error, error_size, "Not enough memory to save undo state.");
                return EDITOR_MEMORY_ERROR;
            }
        }
    }

    *copy_out = copy;
    return EDITOR_OK;
}

static EditorStatus ensure_capacity(Editor *editor, size_t required,
                                    char *error, size_t error_size)
{
    size_t new_capacity;
    char **new_lines;

    if (required <= editor->capacity) {
        return EDITOR_OK;
    }

    new_capacity = editor->capacity == 0 ? 8 : editor->capacity;
    while (new_capacity < required) {
        if (new_capacity > ((size_t)-1) / 2) {
            set_error(error, error_size, "The document is too large.");
            return EDITOR_MEMORY_ERROR;
        }
        new_capacity *= 2;
    }

    if (new_capacity > ((size_t)-1) / sizeof(*new_lines)) {
        set_error(error, error_size, "The document is too large.");
        return EDITOR_MEMORY_ERROR;
    }

    new_lines = realloc(editor->lines, new_capacity * sizeof(*new_lines));
    if (new_lines == NULL) {
        set_error(error, error_size, "Not enough memory to grow the document.");
        return EDITOR_MEMORY_ERROR;
    }

    editor->lines = new_lines;
    editor->capacity = new_capacity;
    return EDITOR_OK;
}

static void replace_undo_state(Editor *editor, char **new_undo,
                               size_t new_undo_count)
{
    free_lines(editor->undo_lines, editor->undo_count);
    editor->undo_lines = new_undo;
    editor->undo_count = new_undo_count;
    editor->has_undo = 1;
}

void editor_init(Editor *editor)
{
    if (editor != NULL) {
        memset(editor, 0, sizeof(*editor));
    }
}

void editor_destroy(Editor *editor)
{
    if (editor != NULL) {
        free_lines(editor->lines, editor->count);
        free_lines(editor->undo_lines, editor->undo_count);
        editor_init(editor);
    }
}

size_t editor_line_count(const Editor *editor)
{
    return editor == NULL ? 0 : editor->count;
}

const char *editor_line_at(const Editor *editor, size_t index)
{
    if (editor == NULL || index >= editor->count) {
        return NULL;
    }
    return editor->lines[index];
}

size_t editor_word_count(const Editor *editor)
{
    size_t words = 0;
    size_t index;

    if (editor == NULL) {
        return 0;
    }

    for (index = 0; index < editor->count; index++) {
        const unsigned char *cursor = (const unsigned char *)editor->lines[index];
        int in_word = 0;

        while (*cursor != '\0') {
            if (isspace(*cursor)) {
                in_word = 0;
            } else if (!in_word) {
                words++;
                in_word = 1;
            }
            cursor++;
        }
    }
    return words;
}

EditorStatus editor_insert(Editor *editor, size_t line_number,
                           const char *text, char *error, size_t error_size)
{
    char **undo_copy = NULL;
    char *new_line;
    EditorStatus status;
    size_t index;

    if (editor == NULL || text == NULL) {
        set_error(error, error_size, "Invalid editor or line text.");
        return EDITOR_INVALID_INPUT;
    }
    if (line_number == 0 || line_number > editor->count + 1) {
        set_error(error, error_size, "Line number must be between 1 and %zu.",
                  editor->count + 1);
        return EDITOR_OUT_OF_RANGE;
    }
    if (editor->count == (size_t)-1) {
        set_error(error, error_size, "The document is too large.");
        return EDITOR_MEMORY_ERROR;
    }

    status = copy_lines(editor, &undo_copy, error, error_size);
    if (status != EDITOR_OK) {
        return status;
    }
    new_line = duplicate_string(text);
    if (new_line == NULL) {
        free_lines(undo_copy, editor->count);
        set_error(error, error_size, "Not enough memory to insert the line.");
        return EDITOR_MEMORY_ERROR;
    }
    status = ensure_capacity(editor, editor->count + 1, error, error_size);
    if (status != EDITOR_OK) {
        free(new_line);
        free_lines(undo_copy, editor->count);
        return status;
    }

    index = line_number - 1;
    memmove(&editor->lines[index + 1], &editor->lines[index],
            (editor->count - index) * sizeof(*editor->lines));
    editor->lines[index] = new_line;
    editor->count++;
    replace_undo_state(editor, undo_copy, editor->count - 1);
    return EDITOR_OK;
}

EditorStatus editor_delete(Editor *editor, size_t line_number,
                           char *error, size_t error_size)
{
    char **undo_copy = NULL;
    EditorStatus status;
    size_t index;

    if (editor == NULL) {
        set_error(error, error_size, "Invalid editor.");
        return EDITOR_INVALID_INPUT;
    }
    if (line_number == 0 || line_number > editor->count) {
        set_error(error, error_size, "Line number must be between 1 and %zu.",
                  editor->count);
        return EDITOR_OUT_OF_RANGE;
    }

    status = copy_lines(editor, &undo_copy, error, error_size);
    if (status != EDITOR_OK) {
        return status;
    }

    index = line_number - 1;
    free(editor->lines[index]);
    memmove(&editor->lines[index], &editor->lines[index + 1],
            (editor->count - index - 1) * sizeof(*editor->lines));
    editor->count--;
    replace_undo_state(editor, undo_copy, editor->count + 1);
    return EDITOR_OK;
}

static char *replace_in_line(const char *line, const char *search_text,
                             const char *replacement, size_t *matches)
{
    const char *cursor = line;
    size_t search_length = strlen(search_text);
    size_t replacement_length = strlen(replacement);
    size_t line_length = strlen(line);
    size_t match_count = 0;
    size_t result_length;
    char *result;
    char *output;

    while ((cursor = strstr(cursor, search_text)) != NULL) {
        match_count++;
        cursor += search_length;
    }
    *matches = match_count;
    if (match_count == 0) {
        return duplicate_string(line);
    }

    if (replacement_length >= search_length) {
        size_t growth = replacement_length - search_length;
        if (growth != 0 && match_count > (((size_t)-1) - line_length - 1) / growth) {
            return NULL;
        }
        result_length = line_length + match_count * growth;
    } else {
        result_length = line_length - match_count * (search_length - replacement_length);
    }

    result = malloc(result_length + 1);
    if (result == NULL) {
        return NULL;
    }
    output = result;
    cursor = line;

    for (;;) {
        const char *match = strstr(cursor, search_text);
        size_t prefix_length;

        if (match == NULL) {
            strcpy(output, cursor);
            break;
        }
        prefix_length = (size_t)(match - cursor);
        memcpy(output, cursor, prefix_length);
        output += prefix_length;
        memcpy(output, replacement, replacement_length);
        output += replacement_length;
        cursor = match + search_length;
    }

    return result;
}

EditorStatus editor_replace(Editor *editor, const char *search_text,
                            const char *replacement, size_t *replacement_count,
                            char *error, size_t error_size)
{
    char **undo_copy = NULL;
    char **new_lines = NULL;
    size_t total_matches = 0;
    size_t index;
    EditorStatus status;

    if (replacement_count != NULL) {
        *replacement_count = 0;
    }
    if (editor == NULL || search_text == NULL || replacement == NULL ||
        search_text[0] == '\0') {
        set_error(error, error_size, "Search text must not be empty.");
        return EDITOR_INVALID_INPUT;
    }

    status = copy_lines(editor, &undo_copy, error, error_size);
    if (status != EDITOR_OK) {
        return status;
    }
    if (editor->count > 0) {
        new_lines = malloc(editor->count * sizeof(*new_lines));
        if (new_lines == NULL) {
            free_lines(undo_copy, editor->count);
            set_error(error, error_size, "Not enough memory to prepare replacement.");
            return EDITOR_MEMORY_ERROR;
        }
    }

    for (index = 0; index < editor->count; index++) {
        size_t line_matches = 0;

        new_lines[index] = replace_in_line(editor->lines[index], search_text,
                                           replacement, &line_matches);
        if (new_lines[index] == NULL) {
            free_lines(new_lines, index);
            free_lines(undo_copy, editor->count);
            set_error(error, error_size, "Not enough memory to replace text.");
            return EDITOR_MEMORY_ERROR;
        }
        if (total_matches > (size_t)-1 - line_matches) {
            free_lines(new_lines, index + 1);
            free_lines(undo_copy, editor->count);
            set_error(error, error_size, "Too many replacements.");
            return EDITOR_MEMORY_ERROR;
        }
        total_matches += line_matches;
    }

    if (total_matches == 0) {
        free_lines(new_lines, editor->count);
        free_lines(undo_copy, editor->count);
        set_error(error, error_size, "No matching text was found.");
        return EDITOR_NO_MATCH;
    }

    free_lines(editor->lines, editor->count);
    editor->lines = new_lines;
    editor->capacity = editor->count;
    replace_undo_state(editor, undo_copy, editor->count);
    if (replacement_count != NULL) {
        *replacement_count = total_matches;
    }
    return EDITOR_OK;
}

EditorStatus editor_undo(Editor *editor, char *error, size_t error_size)
{
    char **current_lines;
    size_t current_count;

    if (editor == NULL || !editor->has_undo) {
        set_error(error, error_size, "There is no operation to undo.");
        return EDITOR_INVALID_INPUT;
    }

    current_lines = editor->lines;
    current_count = editor->count;
    editor->lines = editor->undo_lines;
    editor->count = editor->undo_count;
    editor->capacity = editor->undo_count;
    editor->undo_lines = NULL;
    editor->undo_count = 0;
    editor->has_undo = 0;
    free_lines(current_lines, current_count);
    return EDITOR_OK;
}

EditorStatus editor_save(const Editor *editor, const char *path,
                         char *error, size_t error_size)
{
    FILE *file;
    size_t index;
    int failed = 0;

    if (editor == NULL || path == NULL || path[0] == '\0') {
        set_error(error, error_size, "A file path is required.");
        return EDITOR_INVALID_INPUT;
    }
    file = fopen(path, "w");
    if (file == NULL) {
        set_error(error, error_size, "Cannot open '%s' for writing: %s",
                  path, strerror(errno));
        return EDITOR_IO_ERROR;
    }

    for (index = 0; index < editor->count; index++) {
        if (fputs(editor->lines[index], file) == EOF || fputc('\n', file) == EOF) {
            failed = 1;
            break;
        }
    }
    if (fclose(file) != 0) {
        failed = 1;
    }
    if (failed) {
        set_error(error, error_size, "An error occurred while writing '%s'.", path);
        return EDITOR_IO_ERROR;
    }
    return EDITOR_OK;
}

static int append_loaded_line(char ***lines, size_t *count, size_t *capacity,
                              const char *line, size_t length)
{
    char **grown_lines;
    char *copy;
    size_t new_capacity;

    if (*count == *capacity) {
        new_capacity = *capacity == 0 ? 8 : *capacity * 2;
        if (new_capacity < *capacity ||
            new_capacity > ((size_t)-1) / sizeof(**lines)) {
            return 0;
        }
        grown_lines = realloc(*lines, new_capacity * sizeof(**lines));
        if (grown_lines == NULL) {
            return 0;
        }
        *lines = grown_lines;
        *capacity = new_capacity;
    }

    copy = malloc(length + 1);
    if (copy == NULL) {
        return 0;
    }
    memcpy(copy, line, length);
    copy[length] = '\0';
    (*lines)[(*count)++] = copy;
    return 1;
}

EditorStatus editor_load(Editor *editor, const char *path,
                         char *error, size_t error_size)
{
    FILE *file;
    char **loaded_lines = NULL;
    size_t loaded_count = 0;
    size_t loaded_capacity = 0;
    char *line = NULL;
    size_t line_length = 0;
    size_t line_capacity = 0;
    int character;
    int failed = 0;
    EditorStatus failure_status = EDITOR_IO_ERROR;

    if (editor == NULL || path == NULL || path[0] == '\0') {
        set_error(error, error_size, "A file path is required.");
        return EDITOR_INVALID_INPUT;
    }
    file = fopen(path, "r");
    if (file == NULL) {
        set_error(error, error_size, "Cannot open '%s' for reading: %s",
                  path, strerror(errno));
        return EDITOR_IO_ERROR;
    }

    while ((character = fgetc(file)) != EOF) {
        if (character == '\0') {
            set_error(error, error_size, "The file contains a NUL byte and is not plain text.");
            failed = 1;
            failure_status = EDITOR_INVALID_INPUT;
            break;
        }
        if (character == '\n') {
            size_t stored_length = line_length;
            if (stored_length > 0 && line[stored_length - 1] == '\r') {
                stored_length--;
            }
            if (!append_loaded_line(&loaded_lines, &loaded_count, &loaded_capacity,
                                    line == NULL ? "" : line, stored_length)) {
                set_error(error, error_size, "Not enough memory to load the document.");
                failed = 1;
                failure_status = EDITOR_MEMORY_ERROR;
                break;
            }
            line_length = 0;
            continue;
        }
        if (line_length + 1 >= line_capacity) {
            size_t new_capacity = line_capacity == 0 ? 128 : line_capacity * 2;
            char *grown_line;

            if (new_capacity < line_capacity) {
                set_error(error, error_size, "A line in the file is too large.");
                failed = 1;
                failure_status = EDITOR_MEMORY_ERROR;
                break;
            }
            grown_line = realloc(line, new_capacity);
            if (grown_line == NULL) {
                set_error(error, error_size, "Not enough memory to load a line.");
                failed = 1;
                failure_status = EDITOR_MEMORY_ERROR;
                break;
            }
            line = grown_line;
            line_capacity = new_capacity;
        }
        line[line_length++] = (char)character;
        line[line_length] = '\0';
    }

    if (!failed && ferror(file)) {
        set_error(error, error_size, "An error occurred while reading '%s'.", path);
        failed = 1;
        failure_status = EDITOR_IO_ERROR;
    }
    if (!failed && line_length > 0) {
        if (line[line_length - 1] == '\r') {
            line_length--;
        }
        if (!append_loaded_line(&loaded_lines, &loaded_count, &loaded_capacity,
                                line, line_length)) {
            set_error(error, error_size, "Not enough memory to finish loading the document.");
            failed = 1;
            failure_status = EDITOR_MEMORY_ERROR;
        }
    }
    free(line);
    if (fclose(file) != 0 && !failed) {
        set_error(error, error_size, "An error occurred while closing '%s'.", path);
        failed = 1;
        failure_status = EDITOR_IO_ERROR;
    }

    if (failed) {
        free_lines(loaded_lines, loaded_count);
        return failure_status;
    }

    free_lines(editor->lines, editor->count);
    free_lines(editor->undo_lines, editor->undo_count);
    editor->lines = loaded_lines;
    editor->count = loaded_count;
    editor->capacity = loaded_capacity;
    editor->undo_lines = NULL;
    editor->undo_count = 0;
    editor->has_undo = 0;
    return EDITOR_OK;
}
