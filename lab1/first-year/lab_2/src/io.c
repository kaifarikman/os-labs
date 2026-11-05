#include "../include/io.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

static bool read_key(FILE *file, int *key) {
    return fscanf(file, "%d", key) == 1;
}

static void skip_line_break(FILE *file) {
    int c = fgetc(file);

    if (c != '\n' && c != EOF) {
        ungetc(c, file);
    }
}

static char *read_value(FILE *file) {
    size_t capacity = 16, length = 0;
    char *line = malloc(capacity * sizeof(char));

    if (!line) return NULL;
    int c;
    while ((c = fgetc(file)) != EOF && c != '\n') {
        if (length + 1 >= capacity) {
            capacity *= 2;
            char *tmp = realloc(line, capacity * sizeof(char));
            if (!tmp) {
                free(line);
                return NULL;
            }
            line = tmp;
        }

        line[length++] = (char)c;
    }

    if (c == EOF && length == 0) {
        free(line);
        return NULL;
    }

    line[length] = '\0';
    return line;
}

Table *table_read_from_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) return NULL;
    int n;
    if (fscanf(file, "%d", &n) != 1 || n <= 0) {
        fclose(file);
        return NULL;
    }

    Table *table = table_create((size_t)n);
    if (!table) {
        fclose(file);
        return NULL;
    }
    int key;
    for (size_t i = 0; i < table->size; ++i) {
        if (!read_key(file, &key)) {
            table_destroy(table);
            fclose(file);
            return NULL;
        }

        skip_line_break(file);

        char *value = read_value(file);
        if (!value) {
            table_destroy(table);
            fclose(file);
            return NULL;
        }

        table->data[i].key = key;
        table->data[i].value = value;
    }

    fclose(file);
    return table;
}