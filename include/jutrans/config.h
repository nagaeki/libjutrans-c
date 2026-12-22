#ifndef JUTRANS_CONFIG_H
#define JUTRANS_CONFIG_H

#include <jutrans/result.h>

#include <juconf/schema.h>
#include <juconf/tree.h>
#include <juconf/validate.h>

#include <stddef.h>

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

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_CONFIG_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_CONFIG_IMPLEMENTATION_INCLUDED
#define JUTRANS_CONFIG_IMPLEMENTATION_INCLUDED

static void jutrans_config_set_error(
    jutrans_result **error,
    jutrans_status status,
    const char *message)
{
    jutrans_result *result;

    result = NULL;
    if (error != NULL) {
        result = jutrans_result_create(status, message);
        *error = result;
    }
}

JUTRANS_API juconf_tree *jutrans_config_parse(
    const juconf_schema_desc *schema,
    const char *json,
    size_t length,
    jutrans_result **error)
{
    juconf_result *shared_error;
    juconf_tree *tree;
    jutrans_result *mapped;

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
        jutrans_config_set_error(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to validate configuration");
        return NULL;
    }

    mapped = jutrans_result_from_juconf(shared_error);
    juconf_result_destroy(shared_error);
    if (error != NULL) {
        *error = mapped;
    } else {
        jutrans_result_destroy(mapped);
    }
    return NULL;
}

#endif
#endif
