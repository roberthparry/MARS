/**
 * @file calc_storage.c
 * @brief Bounded reads and atomic private file replacement for calculator persistence.
 *
 * Shares staging, syncing and cleanup between preferences and full session snapshots. Missing reads never
 * create storage. Each successful write replaces one record rather than appending a log or database history.
 */
#include <errno.h>
#include <string.h>

#include "file-t.h"
#include "format-t.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_storage_internal.h"

bool calc_storage_read(const string_t *path, size_t limit, string_t **text)
{
    if (!path || !text || *text || string_c_str(path)[0] != '/')
        return false;
    file_t *file = file_new(path);
    if (!file)
        return false;
    if (!file_open_read(file)) {
        bool missing = file_last_error(file) == ENOENT;
        file_free(file);
        return missing;
    }
    string_t *record = string_new();
    bool ok = record != NULL;
    char buffer[4096];
    while (ok) {
        size_t count = 0;
        ok = file_read(file, buffer, sizeof buffer, &count);
        if (!ok || !count)
            break;
        ok = count <= limit - string_byte_length(record) &&
             string_append_bytes(record, buffer, count) >= 0;
    }
    ok = file_close(file) && ok;
    file_free(file);
    ok = ok && !memchr(string_c_str(record), 0, string_byte_length(record));
    if (ok)
        *text = record;
    else
        string_free(record);
    return ok;
}

bool calc_storage_write(const string_t *path, const string_t *text)
{
    const char *bytes = path ? string_c_str(path) : "", *separator = strrchr(bytes, '/');
    if (!text || *bytes != '/' || !separator || !separator[1])
        return false;
    size_t length = (size_t)(separator - bytes);
    string_t *parent = length ? string_substr(path, 0, length) : string_new_with("/");
    file_t *directory = parent ? file_new(parent) : NULL;
    bool ok = directory && file_create_directory(directory, 0700, true);
    file_t *stage = ok ? file_create_temp_directory(parent) : NULL;
    string_t *temporary = stage ? fmt_string("{directory}/record", FMT(directory, file_path(stage))) : NULL;
    file_t *output = temporary ? file_new(temporary) : NULL, *destination = file_new(path);
    ok = stage && output && destination && file_open(output, FILE_MODE_CREATE_NEW, FILE_ACCESS_WRITE);
    size_t written = 0;
    while (ok && written < string_byte_length(text)) {
        size_t count = 0;
        ok = file_write(output, string_c_str(text) + written, string_byte_length(text) - written, &count) && count > 0;
        written += count;
    }
    ok = ok && file_sync(output, false);
    if (output)
        ok = file_close(output) && ok;
    if (ok)
        ok = file_chmod(output, 0600) && file_move(output, destination, true);
    if (output && !ok)
        file_delete(output);
    if (stage)
        file_remove_directory(stage);
    file_free(destination);
    file_free(output);
    string_free(temporary);
    file_free(stage);
    file_free(directory);
    string_free(parent);
    return ok;
}
