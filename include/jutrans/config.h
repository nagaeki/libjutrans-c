#ifndef JUTRANS_CONFIG_H
#define JUTRANS_CONFIG_H

#include <jutrans/result.h>

#include <juconf/schema.h>
#include <juconf/tree.h>
#include <juconf/validate.h>

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Strictly decodes one JSON value against a shared Configuration Schema,
 * validates the complete configuration, and returns a read-only libjuconf
 * Configuration Tree. Failures are mapped into jutrans_result while retaining
 * the libjuconf message and normalized configuration path.
 */
JUTRANS_API juconf_tree *jutrans_config_parse(
    const juconf_schema_desc *schema,
    const char *json,
    size_t length,
    jutrans_result **error);
/*
 * Creates a caller-owned failure result and stores it in *error. The path is
 * optional. When error is NULL, the result is discarded.
 */
JUTRANS_API void jutrans_config_report(
    jutrans_result **error,
    jutrans_status status,
    const char *message,
    const char *path);
/*
 * Returns a new path containing parent plus one segment. The returned path and
 * parent have the same ownership rules as libjuconf-c paths.
 */
JUTRANS_API juconf_path *jutrans_config_append_path(
    const juconf_path *parent,
    const char *segment,
    jutrans_result **error);
/*
 * Reads a scalar from a tree that has already passed schema validation.
 * Returned strings are borrowed from the tree.
 */
JUTRANS_API int jutrans_config_read_string(
    const juconf_tree *tree,
    const juconf_path *path,
    const char **value,
    size_t *length,
    jutrans_result **error);
JUTRANS_API int jutrans_config_read_bool(
    const juconf_tree *tree,
    const juconf_path *path,
    int *value,
    jutrans_result **error);
JUTRANS_API int jutrans_config_read_int64(
    const juconf_tree *tree,
    const juconf_path *path,
    int64_t *value,
    jutrans_result **error);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_CONFIG_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_CONFIG_IMPLEMENTATION_INCLUDED
#define JUTRANS_CONFIG_IMPLEMENTATION_INCLUDED

#include <stdlib.h>

static void jutrans_config_report_juconf(
    jutrans_result **error,
    const juconf_result *source)
{
    jutrans_result *mapped;

    mapped = jutrans_result_from_juconf(source);
    if (error != NULL) {
        *error = mapped;
    } else {
        jutrans_result_destroy(mapped);
    }
}

static const juconf_value *jutrans_config_value_at(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_leaf_type expected_type,
    jutrans_result **error)
{
    const juconf_value *value;

    if (tree == NULL || path == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "Configuration tree and path must not be null",
            NULL);
        return NULL;
    }
    value = juconf_tree_get(tree, path, NULL);
    if (value == NULL || juconf_value_type(value) != expected_type) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated configuration tree is inconsistent",
            juconf_path_text(path));
        return NULL;
    }
    return value;
}

JUTRANS_API void jutrans_config_report(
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

JUTRANS_API juconf_path *jutrans_config_append_path(
    const juconf_path *parent,
    const char *segment,
    jutrans_result **error)
{
    size_t count;
    const char **segments;
    juconf_result *shared_error;
    juconf_path *path;
    size_t index;

    if (error != NULL) {
        *error = NULL;
    }
    if (parent == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "Configuration path parent is null",
            NULL);
        return NULL;
    }
    if (segment == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "Configuration path segment is null",
            NULL);
        return NULL;
    }
    count = juconf_path_segment_count(parent);
    if (count == (size_t)-1 ||
        count + 1 > (size_t)-1 / sizeof(*segments)) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate configuration path",
            NULL);
        return NULL;
    }
    segments = (const char **)malloc((count + 1) * sizeof(*segments));
    if (segments == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate configuration path",
            NULL);
        return NULL;
    }
    for (index = 0; index < count; index++) {
        segments[index] = juconf_path_segment(parent, index);
    }
    segments[count] = segment;
    shared_error = NULL;
    path = juconf_path_from_segments(segments, count + 1, &shared_error);
    free(segments);
    if (path == NULL) {
        if (shared_error != NULL) {
            jutrans_config_report_juconf(error, shared_error);
            juconf_result_destroy(shared_error);
        } else {
            jutrans_config_report(
                error,
                JUTRANS_STATUS_INTERNAL_ERROR,
                "Unable to allocate configuration path",
                NULL);
        }
    }
    return path;
}

JUTRANS_API int jutrans_config_read_string(
    const juconf_tree *tree,
    const juconf_path *path,
    const char **value,
    size_t *length,
    jutrans_result **error)
{
    const juconf_value *scalar;

    if (error != NULL) {
        *error = NULL;
    }
    if (value == NULL || length == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "Configuration string output is null",
            NULL);
        return 0;
    }
    scalar = jutrans_config_value_at(
        tree,
        path,
        JUCONF_LEAF_STRING,
        error);
    if (scalar == NULL) {
        return 0;
    }
    *value = juconf_value_as_string(scalar, length);
    if (*value == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated configuration string is unavailable",
            juconf_path_text(path));
        return 0;
    }
    return 1;
}

JUTRANS_API int jutrans_config_read_bool(
    const juconf_tree *tree,
    const juconf_path *path,
    int *value,
    jutrans_result **error)
{
    const juconf_value *scalar;

    if (error != NULL) {
        *error = NULL;
    }
    if (value == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "Configuration boolean output is null",
            NULL);
        return 0;
    }
    scalar = jutrans_config_value_at(
        tree,
        path,
        JUCONF_LEAF_BOOL,
        error);
    if (scalar == NULL) {
        return 0;
    }
    *value = juconf_value_as_bool(scalar) ? 1 : 0;
    return 1;
}

JUTRANS_API int jutrans_config_read_int64(
    const juconf_tree *tree,
    const juconf_path *path,
    int64_t *value,
    jutrans_result **error)
{
    const juconf_value *scalar;

    if (error != NULL) {
        *error = NULL;
    }
    if (value == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "Configuration integer output is null",
            NULL);
        return 0;
    }
    scalar = jutrans_config_value_at(
        tree,
        path,
        JUCONF_LEAF_INT64,
        error);
    if (scalar == NULL) {
        return 0;
    }
    *value = juconf_value_as_int64(scalar);
    return 1;
}

JUTRANS_API juconf_tree *jutrans_config_parse(
    const juconf_schema_desc *schema,
    const char *json,
    size_t length,
    jutrans_result **error)
{
    juconf_result *shared_error;
    juconf_tree *tree;

    if (error != NULL) {
        *error = NULL;
    }
    shared_error = NULL;
    tree = juconf_tree_validate_json(
        schema,
        json,
        length,
        &shared_error);
    if (tree != NULL) {
        juconf_result_destroy(shared_error);
        return tree;
    }
    if (shared_error == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to validate configuration",
            NULL);
        return NULL;
    }

    jutrans_config_report_juconf(error, shared_error);
    juconf_result_destroy(shared_error);
    return NULL;
}

#endif
#endif
