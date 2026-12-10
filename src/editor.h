#ifndef LINE_EDITOR_H
#define LINE_EDITOR_H

#include <stddef.h>

typedef struct {
    char **lines;
    size_t count;
    size_t capacity;
    char **undo_lines;
    size_t undo_count;
    int has_undo;
} Editor;

typedef enum {
    EDITOR_OK,
    EDITOR_INVALID_INPUT,
    EDITOR_OUT_OF_RANGE,
    EDITOR_NO_MATCH,
    EDITOR_IO_ERROR,
    EDITOR_MEMORY_ERROR
} EditorStatus;

void editor_init(Editor *editor);
void editor_destroy(Editor *editor);
size_t editor_line_count(const Editor *editor);
const char *editor_line_at(const Editor *editor, size_t index);
size_t editor_word_count(const Editor *editor);

EditorStatus editor_insert(Editor *editor, size_t line_number,
                           const char *text, char *error, size_t error_size);
EditorStatus editor_delete(Editor *editor, size_t line_number,
                           char *error, size_t error_size);
EditorStatus editor_replace(Editor *editor, const char *search_text,
                            const char *replacement, size_t *replacement_count,
                            char *error, size_t error_size);
EditorStatus editor_undo(Editor *editor, char *error, size_t error_size);
EditorStatus editor_save(const Editor *editor, const char *path,
                         char *error, size_t error_size);
EditorStatus editor_load(Editor *editor, const char *path,
                         char *error, size_t error_size);

#endif
