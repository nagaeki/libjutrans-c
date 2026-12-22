#ifndef JUTRANS_RESULT_H
#define JUTRANS_RESULT_H

#include <jutrans/plan.h>

#include <juconf/result.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jutrans_result jutrans_result;

typedef enum jutrans_status {
    JUTRANS_STATUS_OK = 1,
    JUTRANS_STATUS_INVALID_ARGUMENT = 2,
    JUTRANS_STATUS_INVALID_JSON = 3,
    JUTRANS_STATUS_INVALID_REQUEST = 4,
    JUTRANS_STATUS_UNSUPPORTED_FORMAT_VERSION = 5,
    JUTRANS_STATUS_UNSUPPORTED_TARGET = 6,
    JUTRANS_STATUS_INVALID_CONFIGURATION = 7,
    JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION = 8,
    JUTRANS_STATUS_INTERNAL_ERROR = 9
} jutrans_status;

JUTRANS_API jutrans_result *jutrans_result_create(
    jutrans_status status,
    const char *message);
JUTRANS_API int jutrans_result_set_path(
    jutrans_result *result,
    const char *path);
JUTRANS_API int jutrans_result_set_failure(
    jutrans_result *result,
    jutrans_status status,
    const char *message,
    const char *path);
JUTRANS_API int jutrans_result_attach_plan(
    jutrans_result *result,
    jutrans_plan *plan);
JUTRANS_API jutrans_status jutrans_result_get_status(
    const jutrans_result *result);
JUTRANS_API const char *jutrans_result_get_message(
    const jutrans_result *result);
JUTRANS_API const char *jutrans_result_get_path(
    const jutrans_result *result);
JUTRANS_API const jutrans_plan *jutrans_result_get_plan(
    const jutrans_result *result);
/*
 * Maps a shared libjuconf-c result into the translation result model while
 * preserving its status, message, and configuration path. The source remains
 * owned by the caller.
 */
JUTRANS_API jutrans_result *jutrans_result_from_juconf(
    const juconf_result *source);
JUTRANS_API void jutrans_result_destroy(jutrans_result *result);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_RESULT_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_RESULT_IMPLEMENTATION_INCLUDED
#define JUTRANS_RESULT_IMPLEMENTATION_INCLUDED

#include <stdlib.h>
#include <string.h>

struct jutrans_result {
    jutrans_status status;
    char *message;
    char *path;
    jutrans_plan *plan;
};

static char *jutrans_result_copy_string(const char *value)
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

JUTRANS_API jutrans_result *jutrans_result_create(
    jutrans_status status,
    const char *message)
{
    jutrans_result *result;
    const char *message_to_copy;

    result = (jutrans_result *)calloc(1, sizeof(*result));
    if (result == NULL) {
        return NULL;
    }

    message_to_copy = message == NULL ? "" : message;
    result->message = jutrans_result_copy_string(message_to_copy);
    if (result->message == NULL) {
        free(result);
        return NULL;
    }

    result->status = status;
    return result;
}

JUTRANS_API int jutrans_result_set_path(
    jutrans_result *result,
    const char *path)
{
    char *copy;

    if (result == NULL) {
        return 0;
    }

    copy = NULL;
    if (path != NULL) {
        copy = jutrans_result_copy_string(path);
        if (copy == NULL) {
            return 0;
        }
    }

    free(result->path);
    result->path = copy;
    return 1;
}

JUTRANS_API int jutrans_result_set_failure(
    jutrans_result *result,
    jutrans_status status,
    const char *message,
    const char *path)
{
    char *message_copy;
    char *path_copy;

    if (result == NULL || message == NULL) {
        return 0;
    }

    message_copy = jutrans_result_copy_string(message);
    if (message_copy == NULL) {
        return 0;
    }

    path_copy = NULL;
    if (path != NULL) {
        path_copy = jutrans_result_copy_string(path);
        if (path_copy == NULL) {
            free(message_copy);
            return 0;
        }
    }

    jutrans_plan_destroy(result->plan);
    result->plan = NULL;
    free(result->message);
    free(result->path);
    result->status = status;
    result->message = message_copy;
    result->path = path_copy;
    return 1;
}

JUTRANS_API int jutrans_result_attach_plan(
    jutrans_result *result,
    jutrans_plan *plan)
{
    if (result == NULL || plan == NULL ||
        result->status != JUTRANS_STATUS_OK) {
        return 0;
    }

    jutrans_plan_destroy(result->plan);
    result->plan = plan;
    return 1;
}

JUTRANS_API jutrans_status jutrans_result_get_status(
    const jutrans_result *result)
{
    if (result == NULL) {
        return JUTRANS_STATUS_INVALID_ARGUMENT;
    }
    return result->status;
}

JUTRANS_API const char *jutrans_result_get_message(
    const jutrans_result *result)
{
    if (result == NULL) {
        return NULL;
    }
    return result->message;
}

JUTRANS_API const char *jutrans_result_get_path(
    const jutrans_result *result)
{
    if (result == NULL) {
        return NULL;
    }
    return result->path;
}

JUTRANS_API const jutrans_plan *jutrans_result_get_plan(
    const jutrans_result *result)
{
    if (result == NULL) {
        return NULL;
    }
    return result->plan;
}

static jutrans_status jutrans_result_status_from_juconf(
    juconf_status status)
{
    switch (status) {
    case JUCONF_STATUS_OK:
        return JUTRANS_STATUS_OK;
    case JUCONF_STATUS_INVALID_ARGUMENT:
    case JUCONF_STATUS_INVALID_PATH:
        return JUTRANS_STATUS_INVALID_ARGUMENT;
    case JUCONF_STATUS_INVALID_JSON:
        return JUTRANS_STATUS_INVALID_JSON;
    case JUCONF_STATUS_INVALID_VALUE:
    case JUCONF_STATUS_MISSING_REQUIRED:
    case JUCONF_STATUS_DUPLICATE_IDENTITY:
    case JUCONF_STATUS_VALIDATION_FAILED:
        return JUTRANS_STATUS_INVALID_CONFIGURATION;
    case JUCONF_STATUS_UNKNOWN_FIELD:
        return JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION;
    case JUCONF_STATUS_INVALID_SCHEMA:
    case JUCONF_STATUS_INTERNAL_ERROR:
    default:
        return JUTRANS_STATUS_INTERNAL_ERROR;
    }
}

JUTRANS_API jutrans_result *jutrans_result_from_juconf(
    const juconf_result *source)
{
    jutrans_result *result;
    const char *path;

    if (source == NULL) {
        return jutrans_result_create(
            JUTRANS_STATUS_INTERNAL_ERROR,
            "libjuconf returned no result");
    }
    result = jutrans_result_create(
        jutrans_result_status_from_juconf(
            juconf_result_status(source)),
        juconf_result_message(source));
    if (result == NULL) {
        return NULL;
    }
    path = juconf_result_path(source);
    if (path != NULL && !jutrans_result_set_path(result, path)) {
        jutrans_result_destroy(result);
        return NULL;
    }
    return result;
}

JUTRANS_API void jutrans_result_destroy(jutrans_result *result)
{
    if (result == NULL) {
        return;
    }

    jutrans_plan_destroy(result->plan);
    free(result->message);
    free(result->path);
    free(result);
}

#endif
#endif
