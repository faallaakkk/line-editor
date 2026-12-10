#include "../src/editor.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_line(const Editor *editor, size_t index, const char *expected)
{
    const char *actual = editor_line_at(editor, index);
    if (actual == NULL) {
        fprintf(stderr, "Expected line %zu ('%s') but document has %zu lines.\n",
                index + 1, expected, editor_line_count(editor));
    }
    assert(actual != NULL);
    assert(strcmp(actual, expected) == 0);
}

int main(void)
{
    Editor editor;
    char error[256] = "";
    size_t replacements;
    FILE *file;

    editor_init(&editor);
    assert(editor_line_count(&editor) == 0);
    assert(editor_line_at(&editor, 0) == NULL);

    assert(editor_insert(&editor, 1, "first line", error, sizeof(error)) == EDITOR_OK);
    assert(editor_insert(&editor, 2, "last line", error, sizeof(error)) == EDITOR_OK);
    assert(editor_insert(&editor, 2, "middle line", error, sizeof(error)) == EDITOR_OK);
    expect_line(&editor, 0, "first line");
    expect_line(&editor, 1, "middle line");
    expect_line(&editor, 2, "last line");

    assert(editor_insert(&editor, 1, "new first line", error, sizeof(error)) == EDITOR_OK);
    expect_line(&editor, 0, "new first line");
    expect_line(&editor, 1, "first line");
    expect_line(&editor, 2, "middle line");
    expect_line(&editor, 3, "last line");
    assert(editor_delete(&editor, 3, error, sizeof(error)) == EDITOR_OK);
    expect_line(&editor, 2, "last line");
    assert(editor_delete(&editor, 1, error, sizeof(error)) == EDITOR_OK);
    expect_line(&editor, 0, "first line");
    expect_line(&editor, 1, "last line");
    assert(editor_delete(&editor, 2, error, sizeof(error)) == EDITOR_OK);
    expect_line(&editor, 0, "first line");
    assert(editor_delete(&editor, 1, error, sizeof(error)) == EDITOR_OK);
    assert(editor_line_count(&editor) == 0);

    assert(editor_delete(&editor, 1, error, sizeof(error)) == EDITOR_OUT_OF_RANGE);
    assert(editor_insert(&editor, 0, "invalid", error, sizeof(error)) == EDITOR_OUT_OF_RANGE);
    assert(editor_insert(&editor, 1, "one two one", error, sizeof(error)) == EDITOR_OK);
    assert(editor_insert(&editor, 2, "three", error, sizeof(error)) == EDITOR_OK);
    assert(editor_word_count(&editor) == 4);

    assert(editor_replace(&editor, "one", "single", &replacements,
                          error, sizeof(error)) == EDITOR_OK);
    assert(replacements == 2);
    expect_line(&editor, 0, "single two single");
    assert(editor_undo(&editor, error, sizeof(error)) == EDITOR_OK);
    expect_line(&editor, 0, "one two one");
    expect_line(&editor, 1, "three");

    assert(editor_insert(&editor, 3, "four", error, sizeof(error)) == EDITOR_OK);
    assert(editor_undo(&editor, error, sizeof(error)) == EDITOR_OK);
    assert(editor_line_count(&editor) == 2);
    assert(editor_delete(&editor, 1, error, sizeof(error)) == EDITOR_OK);
    assert(editor_undo(&editor, error, sizeof(error)) == EDITOR_OK);
    expect_line(&editor, 0, "one two one");
    expect_line(&editor, 1, "three");
    assert(editor_undo(&editor, error, sizeof(error)) == EDITOR_INVALID_INPUT);

    editor_destroy(&editor);
    editor_init(&editor);
    assert(editor_insert(&editor, 1, "alpha beta", error, sizeof(error)) == EDITOR_OK);
    assert(editor_insert(&editor, 2, "beta gamma", error, sizeof(error)) == EDITOR_OK);
    assert(strstr(editor_line_at(&editor, 0), "alpha") != NULL);
    assert(strstr(editor_line_at(&editor, 1), "missing") == NULL);
    assert(editor_save(&editor, "tests/test_document.tmp.txt",
                       error, sizeof(error)) == EDITOR_OK);

    file = fopen("tests/test_document.tmp.txt", "a");
    assert(file != NULL);
    assert(fputs("last without newline", file) >= 0);
    assert(fclose(file) == 0);
    assert(editor_load(&editor, "tests/test_document.tmp.txt",
                       error, sizeof(error)) == EDITOR_OK);
    assert(editor_line_count(&editor) == 3);
    expect_line(&editor, 0, "alpha beta");
    expect_line(&editor, 1, "beta gamma");
    expect_line(&editor, 2, "last without newline");
    assert(remove("tests/test_document.tmp.txt") == 0);

    file = fopen("tests/test_invalid.tmp.txt", "wb");
    assert(file != NULL);
    {
        const char invalid_contents[] = {'x', '\0', 'y'};
        assert(fwrite(invalid_contents, 1, sizeof(invalid_contents), file) ==
               sizeof(invalid_contents));
    }
    assert(fclose(file) == 0);
    assert(editor_load(&editor, "tests/test_invalid.tmp.txt",
                       error, sizeof(error)) == EDITOR_INVALID_INPUT);
    assert(editor_line_count(&editor) == 3);
    assert(remove("tests/test_invalid.tmp.txt") == 0);

    assert(editor_load(&editor, "tests/file-that-does-not-exist.txt",
                       error, sizeof(error)) == EDITOR_IO_ERROR);
    assert(editor_line_count(&editor) == 3);
    editor_destroy(&editor);
    puts("All editor API tests passed.");
    return 0;
}
