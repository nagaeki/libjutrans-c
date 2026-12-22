#ifndef JUTRANS_REQUEST_H
#define JUTRANS_REQUEST_H

#include <jutrans/result.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jutrans_request jutrans_request;

JUTRANS_API jutrans_request *jutrans_request_parse(
    const char *json,
    size_t length,
    jutrans_result **error);
JUTRANS_API int jutrans_request_get_format_version(
    const jutrans_request *request);
JUTRANS_API const char *jutrans_request_get_target(
    const jutrans_request *request);
JUTRANS_API const char *jutrans_request_get_configuration(
    const jutrans_request *request,
    size_t *length);
JUTRANS_API void jutrans_request_destroy(jutrans_request *request);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_REQUEST_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_REQUEST_IMPLEMENTATION_INCLUDED
#define JUTRANS_REQUEST_IMPLEMENTATION_INCLUDED

#include <json-c/json.h>
#include <juconf/schema.h>
#include <juconf/tree.h>

#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct jutrans_request {
    int format_version;
    char *target;
    char *configuration;
    size_t configuration_length;
};

static char *jutrans_request_copy_string(const char *value)
{
    size_t length;
    char *copy;

    if (value == NULL) {
        return NULL;
    }

    length = strlen(value);
    copy = (char *)malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, value, length + 1);
    return copy;
}

static int jutrans_request_is_whitespace(char value)
{
    return value == ' ' || value == '\t' || value == '\r' || value == '\n';
}

static void jutrans_request_report(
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

/*
 * The shared decoder checks JSON syntax, UTF-8, trailing content, and duplicate
 * object keys before schema restoration. A schema with no declared children is
 * therefore sufficient to validate the JSON document itself without making the
 * request envelope depend on a target-specific configuration schema.
 */
static const juconf_node_desc jutrans_request_json_document_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "root",
    .kind = JUCONF_NODE_OBJECT
};
static const juconf_schema_desc jutrans_request_json_document_schema = {
    .abi_version = JUCONF_ABI_VERSION,
    .identifier = "jutrans.request-json-document",
    .configuration_schema_version = 1,
    .root = &jutrans_request_json_document_desc
};

static struct json_object *jutrans_request_parse_json_document(
    const char *json,
    size_t length,
    jutrans_result **error)
{
    struct json_tokener *tokener;
    struct json_object *root;
    enum json_tokener_error tokener_error;
    size_t parse_end;
    size_t index;

    tokener = json_tokener_new();
    if (tokener == NULL) {
        jutrans_request_report(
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
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_JSON,
            "JSON input is malformed",
            NULL);
        return NULL;
    }
    json_tokener_free(tokener);

    for (index = parse_end; index < length; index++) {
        if (!jutrans_request_is_whitespace(json[index])) {
            json_object_put(root);
            jutrans_request_report(
                error,
                JUTRANS_STATUS_INVALID_JSON,
                "JSON input has trailing content",
                NULL);
            return NULL;
        }
    }
    return root;
}

static int jutrans_request_validate_json_document(
    const char *json,
    size_t length,
    const struct json_object *root,
    jutrans_result **error)
{
    juconf_result *shared_error;
    juconf_status status;
    juconf_tree *tree;
    jutrans_result *mapped;

    if (error != NULL) {
        *error = NULL;
    }
    shared_error = NULL;
    tree = juconf_tree_from_json(
        &jutrans_request_json_document_schema,
        json,
        length,
        &shared_error);
    if (tree != NULL) {
        juconf_tree_destroy(tree);
        juconf_result_destroy(shared_error);
        return 1;
    }
    if (shared_error == NULL) {
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to validate JSON input",
            NULL);
        return 0;
    }

    status = juconf_result_status(shared_error);
    if (status == JUCONF_STATUS_INVALID_VALUE &&
        json_object_is_type(root, json_type_object)) {
        juconf_result_destroy(shared_error);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_JSON,
            "JSON input contains an embedded-NUL object key",
            NULL);
        return 0;
    }
    if (status != JUCONF_STATUS_INVALID_ARGUMENT &&
        status != JUCONF_STATUS_INVALID_JSON &&
        status != JUCONF_STATUS_INTERNAL_ERROR) {
        juconf_result_destroy(shared_error);
        return 1;
    }

    mapped = jutrans_result_from_juconf(shared_error);
    juconf_result_destroy(shared_error);
    if (error != NULL) {
        *error = mapped;
    } else {
        jutrans_result_destroy(mapped);
    }
    return 0;
}

JUTRANS_API jutrans_request *jutrans_request_parse(
    const char *json,
    size_t length,
    jutrans_result **error)
{
    struct json_object *root;
    struct json_object *format_version_object;
    struct json_object *target_object;
    struct json_object *configuration_object;
    struct json_object_iter iter;
    const char *target;
    const char *serialized_configuration;
    int target_length;
    int64_t format_version;
    jutrans_request *request;

    if (error != NULL) {
        *error = NULL;
    }
    if (json == NULL) {
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "JSON input is null",
            NULL);
        return NULL;
    }
    if (length == 0 || length > (size_t)INT_MAX) {
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_JSON,
            "JSON input is empty or too large",
            NULL);
        return NULL;
    }
    root = jutrans_request_parse_json_document(json, length, error);
    if (root == NULL) {
        return NULL;
    }
    if (!jutrans_request_validate_json_document(
            json,
            length,
            root,
            error)) {
        json_object_put(root);
        return NULL;
    }

    if (!json_object_is_type(root, json_type_object)) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_REQUEST,
            "Translation Request root must be an object",
            NULL);
        return NULL;
    }

    json_object_object_foreachC(root, iter) {
        if (strcmp(iter.key, "format_version") != 0 &&
            strcmp(iter.key, "target") != 0 &&
            strcmp(iter.key, "configuration") != 0) {
            jutrans_request_report(
                error,
                JUTRANS_STATUS_INVALID_REQUEST,
                "Translation Request contains an unknown field",
                iter.key);
            json_object_put(root);
            return NULL;
        }
    }

    if (!json_object_object_get_ex(
            root,
            "format_version",
            &format_version_object)) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_REQUEST,
            "Translation Request is missing format_version",
            "format_version");
        return NULL;
    }
    if (!json_object_is_type(format_version_object, json_type_int)) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_REQUEST,
            "format_version must be an integer",
            "format_version");
        return NULL;
    }
    format_version = json_object_get_int64(format_version_object);
    if (format_version != 1) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_UNSUPPORTED_FORMAT_VERSION,
            "format_version is not supported",
            "format_version");
        return NULL;
    }

    if (!json_object_object_get_ex(root, "target", &target_object)) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_REQUEST,
            "Translation Request is missing target",
            "target");
        return NULL;
    }
    if (!json_object_is_type(target_object, json_type_string)) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_REQUEST,
            "target must be a string",
            "target");
        return NULL;
    }
    target = json_object_get_string(target_object);
    target_length = json_object_get_string_len(target_object);
    if (target == NULL || target_length <= 0 ||
        strlen(target) != (size_t)target_length) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_REQUEST,
            "target must be a nonempty string without NUL bytes",
            "target");
        return NULL;
    }

    if (!json_object_object_get_ex(
            root,
            "configuration",
            &configuration_object)) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_REQUEST,
            "Translation Request is missing configuration",
            "configuration");
        return NULL;
    }
    if (!json_object_is_type(configuration_object, json_type_object)) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INVALID_REQUEST,
            "configuration must be an object",
            "configuration");
        return NULL;
    }

    request = (jutrans_request *)calloc(1, sizeof(*request));
    if (request == NULL) {
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate Translation Request",
            NULL);
        return NULL;
    }

    request->format_version = (int)format_version;
    request->target = jutrans_request_copy_string(target);
    if (request->target == NULL) {
        jutrans_request_destroy(request);
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to retain target",
            NULL);
        return NULL;
    }

    serialized_configuration = json_object_to_json_string_ext(
        configuration_object,
        JSON_C_TO_STRING_PLAIN);
    if (serialized_configuration == NULL) {
        jutrans_request_destroy(request);
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to retain configuration",
            NULL);
        return NULL;
    }

    request->configuration = jutrans_request_copy_string(
        serialized_configuration);
    if (request->configuration == NULL) {
        jutrans_request_destroy(request);
        json_object_put(root);
        jutrans_request_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to retain configuration",
            NULL);
        return NULL;
    }
    request->configuration_length = strlen(request->configuration);

    json_object_put(root);
    return request;
}

JUTRANS_API int jutrans_request_get_format_version(
    const jutrans_request *request)
{
    if (request == NULL) {
        return 0;
    }
    return request->format_version;
}

JUTRANS_API const char *jutrans_request_get_target(
    const jutrans_request *request)
{
    if (request == NULL) {
        return NULL;
    }
    return request->target;
}

JUTRANS_API const char *jutrans_request_get_configuration(
    const jutrans_request *request,
    size_t *length)
{
    if (length != NULL) {
        *length = 0;
    }
    if (request == NULL) {
        return NULL;
    }
    if (length != NULL) {
        *length = request->configuration_length;
    }
    return request->configuration;
}

JUTRANS_API void jutrans_request_destroy(jutrans_request *request)
{
    if (request == NULL) {
        return;
    }
    free(request->target);
    free(request->configuration);
    free(request);
}

#endif
#endif
