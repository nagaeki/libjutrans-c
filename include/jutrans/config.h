#ifndef JUTRANS_CONFIG_H
#define JUTRANS_CONFIG_H

#include <jutrans/result.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jutrans_config_tree jutrans_config_tree;
typedef struct jutrans_config_node jutrans_config_node;

typedef enum jutrans_config_node_kind {
    JUTRANS_CONFIG_NODE_NULL = 1,
    JUTRANS_CONFIG_NODE_BOOLEAN = 2,
    JUTRANS_CONFIG_NODE_INTEGER = 3,
    JUTRANS_CONFIG_NODE_DOUBLE = 4,
    JUTRANS_CONFIG_NODE_STRING = 5,
    JUTRANS_CONFIG_NODE_ARRAY = 6,
    JUTRANS_CONFIG_NODE_OBJECT = 7
} jutrans_config_node_kind;

JUTRANS_API jutrans_config_tree *jutrans_config_parse(
    const char *json,
    size_t length,
    jutrans_result **error);
JUTRANS_API const jutrans_config_node *jutrans_config_root(
    const jutrans_config_tree *tree);
JUTRANS_API jutrans_config_node_kind jutrans_config_node_get_kind(
    const jutrans_config_node *node);
JUTRANS_API size_t jutrans_config_object_size(
    const jutrans_config_node *node);
JUTRANS_API const jutrans_config_node *jutrans_config_object_get(
    const jutrans_config_node *node,
    const char *key);
JUTRANS_API int jutrans_config_object_get_at(
    const jutrans_config_node *node,
    size_t index,
    const char **key,
    const jutrans_config_node **value);
JUTRANS_API size_t jutrans_config_array_size(
    const jutrans_config_node *node);
JUTRANS_API const jutrans_config_node *jutrans_config_array_get(
    const jutrans_config_node *node,
    size_t index);
JUTRANS_API int jutrans_config_node_get_string(
    const jutrans_config_node *node,
    const char **value,
    size_t *length);
JUTRANS_API int jutrans_config_node_get_boolean(
    const jutrans_config_node *node,
    int *value);
JUTRANS_API int jutrans_config_node_get_integer(
    const jutrans_config_node *node,
    long long *value);
JUTRANS_API void jutrans_config_tree_destroy(jutrans_config_tree *tree);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_CONFIG_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_CONFIG_IMPLEMENTATION_INCLUDED
#define JUTRANS_CONFIG_IMPLEMENTATION_INCLUDED

#include <json-c/json.h>
#include <jutrans/internal/json.h>

#include <limits.h>
#include <stdlib.h>

struct jutrans_config_tree {
    struct json_object *root;
};

static struct json_object *jutrans_config_node_json(
    const jutrans_config_node *node)
{
    return (struct json_object *)(void *)node;
}

static const jutrans_config_node *jutrans_config_node_from_json(
    const struct json_object *object)
{
    return (const jutrans_config_node *)(const void *)object;
}

static int jutrans_config_is_whitespace(char value)
{
    return value == ' ' || value == '\t' || value == '\r' || value == '\n';
}

static void jutrans_config_report(
    jutrans_result **error,
    jutrans_status status,
    const char *message,
    const char *path)
{
    jutrans_result *result;

    result = jutrans_result_create(status, message);
    if (result != NULL && path != NULL) {
        if (!jutrans_result_set_path(result, path)) {
            jutrans_result_destroy(result);
            result = NULL;
        }
    }

    if (error != NULL) {
        *error = result;
    } else {
        jutrans_result_destroy(result);
    }
}

JUTRANS_API jutrans_config_tree *jutrans_config_parse(
    const char *json,
    size_t length,
    jutrans_result **error)
{
    struct json_tokener *tokener;
    struct json_object *root;
    enum json_tokener_error tokener_error;
    jutrans_json_scan_status scan_status;
    size_t parse_end;
    size_t index;
    jutrans_config_tree *tree;

    if (error != NULL) {
        *error = NULL;
    }
    if (json == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "JSON input is null",
            NULL);
        return NULL;
    }
    if (length == 0 || length > (size_t)INT_MAX) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_JSON,
            "JSON input is empty or too large",
            NULL);
        return NULL;
    }

    tokener = json_tokener_new();
    if (tokener == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate JSON parser",
            NULL);
        return NULL;
    }

    json_tokener_set_flags(
        tokener,
        JSON_TOKENER_STRICT | JSON_TOKENER_VALIDATE_UTF8);
    root = json_tokener_parse_ex(tokener, json, (int)length);
    tokener_error = json_tokener_get_error(tokener);
    parse_end = json_tokener_get_parse_end(tokener);

    if (tokener_error != json_tokener_success || root == NULL) {
        json_tokener_free(tokener);
        json_object_put(root);
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_JSON,
            "JSON input is malformed",
            NULL);
        return NULL;
    }
    json_tokener_free(tokener);

    for (index = parse_end; index < length; index++) {
        if (!jutrans_config_is_whitespace(json[index])) {
            json_object_put(root);
            jutrans_config_report(
                error,
                JUTRANS_STATUS_INVALID_JSON,
                "JSON input has trailing content",
                NULL);
            return NULL;
        }
    }

    scan_status = jutrans_json_check_duplicate_object_keys(json, length);
    if (scan_status == JUTRANS_JSON_SCAN_DUPLICATE) {
        json_object_put(root);
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_JSON,
            "JSON input contains duplicate object keys",
            NULL);
        return NULL;
    }
    if (scan_status != JUTRANS_JSON_SCAN_OK) {
        json_object_put(root);
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to validate JSON object keys",
            NULL);
        return NULL;
    }

    tree = (jutrans_config_tree *)calloc(1, sizeof(*tree));
    if (tree == NULL) {
        json_object_put(root);
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate configuration tree",
            NULL);
        return NULL;
    }

    tree->root = root;
    return tree;
}

JUTRANS_API const jutrans_config_node *jutrans_config_root(
    const jutrans_config_tree *tree)
{
    if (tree == NULL) {
        return NULL;
    }
    return jutrans_config_node_from_json(tree->root);
}

JUTRANS_API jutrans_config_node_kind jutrans_config_node_get_kind(
    const jutrans_config_node *node)
{
    struct json_object *object;

    if (node == NULL) {
        return 0;
    }
    object = jutrans_config_node_json(node);
    if (json_object_is_type(object, json_type_null)) {
        return JUTRANS_CONFIG_NODE_NULL;
    }
    if (json_object_is_type(object, json_type_boolean)) {
        return JUTRANS_CONFIG_NODE_BOOLEAN;
    }
    if (json_object_is_type(object, json_type_int)) {
        return JUTRANS_CONFIG_NODE_INTEGER;
    }
    if (json_object_is_type(object, json_type_double)) {
        return JUTRANS_CONFIG_NODE_DOUBLE;
    }
    if (json_object_is_type(object, json_type_string)) {
        return JUTRANS_CONFIG_NODE_STRING;
    }
    if (json_object_is_type(object, json_type_array)) {
        return JUTRANS_CONFIG_NODE_ARRAY;
    }
    if (json_object_is_type(object, json_type_object)) {
        return JUTRANS_CONFIG_NODE_OBJECT;
    }
    return 0;
}

JUTRANS_API size_t jutrans_config_object_size(
    const jutrans_config_node *node)
{
    struct json_object *object;
    int length;

    if (node == NULL ||
        jutrans_config_node_get_kind(node) != JUTRANS_CONFIG_NODE_OBJECT) {
        return 0;
    }

    object = jutrans_config_node_json(node);
    length = json_object_object_length(object);
    return length < 0 ? 0 : (size_t)length;
}

JUTRANS_API const jutrans_config_node *jutrans_config_object_get(
    const jutrans_config_node *node,
    const char *key)
{
    struct json_object *object;
    struct json_object *value;

    if (node == NULL || key == NULL ||
        jutrans_config_node_get_kind(node) != JUTRANS_CONFIG_NODE_OBJECT) {
        return NULL;
    }

    object = jutrans_config_node_json(node);
    if (!json_object_object_get_ex(object, key, &value)) {
        return NULL;
    }
    return jutrans_config_node_from_json(value);
}

JUTRANS_API int jutrans_config_object_get_at(
    const jutrans_config_node *node,
    size_t index,
    const char **key,
    const jutrans_config_node **value)
{
    struct json_object *object;
    struct json_object_iter iter;
    size_t current;

    if (key != NULL) {
        *key = NULL;
    }
    if (value != NULL) {
        *value = NULL;
    }
    if (node == NULL ||
        jutrans_config_node_get_kind(node) != JUTRANS_CONFIG_NODE_OBJECT) {
        return 0;
    }

    object = jutrans_config_node_json(node);
    current = 0;
    json_object_object_foreachC(object, iter) {
        if (current == index) {
            if (key != NULL) {
                *key = iter.key;
            }
            if (value != NULL) {
                *value = jutrans_config_node_from_json(iter.val);
            }
            return 1;
        }
        current++;
    }
    return 0;
}

JUTRANS_API size_t jutrans_config_array_size(
    const jutrans_config_node *node)
{
    struct json_object *object;

    if (node == NULL ||
        jutrans_config_node_get_kind(node) != JUTRANS_CONFIG_NODE_ARRAY) {
        return 0;
    }
    object = jutrans_config_node_json(node);
    return json_object_array_length(object);
}

JUTRANS_API const jutrans_config_node *jutrans_config_array_get(
    const jutrans_config_node *node,
    size_t index)
{
    struct json_object *object;
    struct json_object *value;

    if (node == NULL ||
        jutrans_config_node_get_kind(node) != JUTRANS_CONFIG_NODE_ARRAY ||
        index >= jutrans_config_array_size(node)) {
        return NULL;
    }

    object = jutrans_config_node_json(node);
    value = json_object_array_get_idx(object, index);
    if (value == NULL) {
        return NULL;
    }
    return jutrans_config_node_from_json(value);
}

JUTRANS_API int jutrans_config_node_get_string(
    const jutrans_config_node *node,
    const char **value,
    size_t *length)
{
    struct json_object *object;
    int string_length;

    if (value != NULL) {
        *value = NULL;
    }
    if (length != NULL) {
        *length = 0;
    }
    if (node == NULL ||
        jutrans_config_node_get_kind(node) != JUTRANS_CONFIG_NODE_STRING) {
        return 0;
    }

    object = jutrans_config_node_json(node);
    string_length = json_object_get_string_len(object);
    if (string_length < 0) {
        return 0;
    }
    if (value != NULL) {
        *value = json_object_get_string(object);
    }
    if (length != NULL) {
        *length = (size_t)string_length;
    }
    return 1;
}

JUTRANS_API int jutrans_config_node_get_boolean(
    const jutrans_config_node *node,
    int *value)
{
    if (value != NULL) {
        *value = 0;
    }
    if (node == NULL ||
        jutrans_config_node_get_kind(node) != JUTRANS_CONFIG_NODE_BOOLEAN) {
        return 0;
    }
    if (value != NULL) {
        *value = json_object_get_boolean(jutrans_config_node_json(node)) ? 1 : 0;
    }
    return 1;
}

JUTRANS_API int jutrans_config_node_get_integer(
    const jutrans_config_node *node,
    long long *value)
{
    if (value != NULL) {
        *value = 0;
    }
    if (node == NULL ||
        jutrans_config_node_get_kind(node) != JUTRANS_CONFIG_NODE_INTEGER) {
        return 0;
    }
    if (value != NULL) {
        *value = (long long)json_object_get_int64(
            jutrans_config_node_json(node));
    }
    return 1;
}

JUTRANS_API void jutrans_config_tree_destroy(jutrans_config_tree *tree)
{
    if (tree == NULL) {
        return;
    }
    json_object_put(tree->root);
    free(tree);
}

#endif
#endif
