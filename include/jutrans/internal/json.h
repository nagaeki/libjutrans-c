#ifndef JUTRANS_INTERNAL_JSON_H
#define JUTRANS_INTERNAL_JSON_H

#include <json-c/json.h>

#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef enum jutrans_json_scan_status {
    JUTRANS_JSON_SCAN_OK = 0,
    JUTRANS_JSON_SCAN_DUPLICATE = 1,
    JUTRANS_JSON_SCAN_INTERNAL_ERROR = 2
} jutrans_json_scan_status;

typedef struct jutrans_json_key {
    char *data;
    size_t length;
} jutrans_json_key;

typedef struct jutrans_json_key_set {
    jutrans_json_key *items;
    size_t count;
    size_t capacity;
} jutrans_json_key_set;

static void jutrans_json_skip_whitespace(
    const char **cursor,
    const char *end)
{
    const char *current;

    current = *cursor;
    while (current < end) {
        if (*current == ' ' || *current == '\t' ||
            *current == '\r' || *current == '\n') {
            current++;
        } else {
            break;
        }
    }
    *cursor = current;
}

static int jutrans_json_skip_string(
    const char **cursor,
    const char *end)
{
    const char *current;

    current = *cursor;
    if (current >= end || *current != '"') {
        return 0;
    }
    current++;
    while (current < end) {
        if (*current == '"') {
            *cursor = current + 1;
            return 1;
        }
        if (*current == '\\') {
            current++;
            if (current >= end) {
                return 0;
            }
        }
        current++;
    }
    return 0;
}

static int jutrans_json_decode_string(
    const char *start,
    size_t length,
    char **decoded,
    size_t *decoded_length)
{
    struct json_tokener *tokener;
    struct json_object *object;
    enum json_tokener_error tokener_error;
    const char *value;
    int value_length;
    size_t parse_end;
    char *copy;

    *decoded = NULL;
    *decoded_length = 0;
    if (start == NULL || length == 0 || length > (size_t)INT_MAX) {
        return 0;
    }

    tokener = json_tokener_new();
    if (tokener == NULL) {
        return 0;
    }
    json_tokener_set_flags(
        tokener,
        JSON_TOKENER_STRICT | JSON_TOKENER_VALIDATE_UTF8);
    object = json_tokener_parse_ex(tokener, start, (int)length);
    tokener_error = json_tokener_get_error(tokener);
    parse_end = json_tokener_get_parse_end(tokener);
    json_tokener_free(tokener);

    if (tokener_error != json_tokener_success ||
        object == NULL ||
        parse_end != length ||
        !json_object_is_type(object, json_type_string)) {
        json_object_put(object);
        return 0;
    }

    value = json_object_get_string(object);
    value_length = json_object_get_string_len(object);
    if (value == NULL || value_length < 0) {
        json_object_put(object);
        return 0;
    }

    copy = (char *)malloc((size_t)value_length + 1);
    if (copy == NULL) {
        json_object_put(object);
        return 0;
    }
    memcpy(copy, value, (size_t)value_length);
    copy[value_length] = '\0';
    *decoded = copy;
    *decoded_length = (size_t)value_length;
    json_object_put(object);
    return 1;
}

static void jutrans_json_key_set_release(jutrans_json_key_set *keys)
{
    size_t index;

    for (index = 0; index < keys->count; index++) {
        free(keys->items[index].data);
    }
    free(keys->items);
    keys->items = NULL;
    keys->count = 0;
    keys->capacity = 0;
}

static int jutrans_json_key_set_contains(
    const jutrans_json_key_set *keys,
    const char *data,
    size_t length)
{
    size_t index;

    for (index = 0; index < keys->count; index++) {
        if (keys->items[index].length == length &&
            memcmp(keys->items[index].data, data, length) == 0) {
            return 1;
        }
    }
    return 0;
}

static int jutrans_json_key_set_append(
    jutrans_json_key_set *keys,
    char *data,
    size_t length)
{
    jutrans_json_key *resized;
    size_t new_capacity;

    if (keys->count == keys->capacity) {
        new_capacity = keys->capacity == 0 ? 8 : keys->capacity * 2;
        if (new_capacity < keys->capacity ||
            new_capacity > (size_t)-1 / sizeof(*resized)) {
            return 0;
        }
        resized = (jutrans_json_key *)realloc(
            keys->items,
            new_capacity * sizeof(*resized));
        if (resized == NULL) {
            return 0;
        }
        keys->items = resized;
        keys->capacity = new_capacity;
    }

    keys->items[keys->count].data = data;
    keys->items[keys->count].length = length;
    keys->count++;
    return 1;
}

static jutrans_json_scan_status jutrans_json_scan_value(
    const char **cursor,
    const char *end);

static jutrans_json_scan_status jutrans_json_scan_object(
    const char **cursor,
    const char *end)
{
    const char *current;
    const char *key_start;
    char *decoded;
    size_t decoded_length;
    jutrans_json_key_set keys;
    jutrans_json_scan_status status;

    current = *cursor + 1;
    keys.items = NULL;
    keys.count = 0;
    keys.capacity = 0;
    jutrans_json_skip_whitespace(&current, end);
    if (current < end && *current == '}') {
        *cursor = current + 1;
        return JUTRANS_JSON_SCAN_OK;
    }

    status = JUTRANS_JSON_SCAN_OK;
    for (;;) {
        jutrans_json_skip_whitespace(&current, end);
        if (current >= end || *current != '"') {
            status = JUTRANS_JSON_SCAN_INTERNAL_ERROR;
            break;
        }
        key_start = current;
        if (!jutrans_json_skip_string(&current, end) ||
            !jutrans_json_decode_string(
                key_start,
                (size_t)(current - key_start),
                &decoded,
                &decoded_length)) {
            status = JUTRANS_JSON_SCAN_INTERNAL_ERROR;
            break;
        }
        if (jutrans_json_key_set_contains(
                &keys,
                decoded,
                decoded_length)) {
            free(decoded);
            status = JUTRANS_JSON_SCAN_DUPLICATE;
            break;
        }
        if (!jutrans_json_key_set_append(
                &keys,
                decoded,
                decoded_length)) {
            free(decoded);
            status = JUTRANS_JSON_SCAN_INTERNAL_ERROR;
            break;
        }

        jutrans_json_skip_whitespace(&current, end);
        if (current >= end || *current != ':') {
            status = JUTRANS_JSON_SCAN_INTERNAL_ERROR;
            break;
        }
        current++;
        jutrans_json_skip_whitespace(&current, end);
        status = jutrans_json_scan_value(&current, end);
        if (status != JUTRANS_JSON_SCAN_OK) {
            break;
        }

        jutrans_json_skip_whitespace(&current, end);
        if (current >= end) {
            status = JUTRANS_JSON_SCAN_INTERNAL_ERROR;
            break;
        }
        if (*current == ',') {
            current++;
            continue;
        }
        if (*current == '}') {
            current++;
            *cursor = current;
            status = JUTRANS_JSON_SCAN_OK;
            break;
        }
        status = JUTRANS_JSON_SCAN_INTERNAL_ERROR;
        break;
    }

    jutrans_json_key_set_release(&keys);
    return status;
}

static jutrans_json_scan_status jutrans_json_scan_array(
    const char **cursor,
    const char *end)
{
    const char *current;
    jutrans_json_scan_status status;

    current = *cursor + 1;
    jutrans_json_skip_whitespace(&current, end);
    if (current < end && *current == ']') {
        *cursor = current + 1;
        return JUTRANS_JSON_SCAN_OK;
    }

    for (;;) {
        status = jutrans_json_scan_value(&current, end);
        if (status != JUTRANS_JSON_SCAN_OK) {
            return status;
        }
        jutrans_json_skip_whitespace(&current, end);
        if (current >= end) {
            return JUTRANS_JSON_SCAN_INTERNAL_ERROR;
        }
        if (*current == ',') {
            current++;
            jutrans_json_skip_whitespace(&current, end);
            continue;
        }
        if (*current == ']') {
            *cursor = current + 1;
            return JUTRANS_JSON_SCAN_OK;
        }
        return JUTRANS_JSON_SCAN_INTERNAL_ERROR;
    }
}

static jutrans_json_scan_status jutrans_json_scan_value(
    const char **cursor,
    const char *end)
{
    const char *current;

    current = *cursor;
    if (current >= end) {
        return JUTRANS_JSON_SCAN_INTERNAL_ERROR;
    }
    if (*current == '{') {
        return jutrans_json_scan_object(cursor, end);
    }
    if (*current == '[') {
        return jutrans_json_scan_array(cursor, end);
    }
    if (*current == '"') {
        if (!jutrans_json_skip_string(cursor, end)) {
            return JUTRANS_JSON_SCAN_INTERNAL_ERROR;
        }
        return JUTRANS_JSON_SCAN_OK;
    }

    while (current < end &&
           *current != ' ' && *current != '\t' &&
           *current != '\r' && *current != '\n' &&
           *current != ',' && *current != ']' && *current != '}') {
        current++;
    }
    if (current == *cursor) {
        return JUTRANS_JSON_SCAN_INTERNAL_ERROR;
    }
    *cursor = current;
    return JUTRANS_JSON_SCAN_OK;
}

static jutrans_json_scan_status jutrans_json_check_duplicate_object_keys(
    const char *json,
    size_t length)
{
    const char *cursor;
    const char *end;
    jutrans_json_scan_status status;

    if (json == NULL || length == 0 || length > (size_t)INT_MAX) {
        return JUTRANS_JSON_SCAN_INTERNAL_ERROR;
    }

    cursor = json;
    end = json + length;
    jutrans_json_skip_whitespace(&cursor, end);
    status = jutrans_json_scan_value(&cursor, end);
    if (status != JUTRANS_JSON_SCAN_OK) {
        return status;
    }
    jutrans_json_skip_whitespace(&cursor, end);
    if (cursor != end) {
        return JUTRANS_JSON_SCAN_INTERNAL_ERROR;
    }
    return JUTRANS_JSON_SCAN_OK;
}

#endif
