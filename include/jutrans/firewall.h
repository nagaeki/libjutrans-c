#ifndef JUTRANS_FIREWALL_H
#define JUTRANS_FIREWALL_H
#define JUTRANS_FIREWALL_DECLARATIONS_IN_PROGRESS

#include <jutrans/config.h>
#include <jutrans/result.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jutrans_firewall jutrans_firewall;

JUTRANS_API jutrans_firewall *jutrans_firewall_parse(
    const char *configuration_json,
    size_t length,
    jutrans_result **error);
JUTRANS_API void jutrans_firewall_destroy(jutrans_firewall *firewall);

#ifdef __cplusplus
}
#endif

#include <jutrans/firewall/actions.h>
#include <jutrans/firewall/match.h>
#include <jutrans/firewall/terms.h>
#include <jutrans/firewall/filters.h>
#include <jutrans/firewall/attachments.h>

#undef JUTRANS_FIREWALL_DECLARATIONS_IN_PROGRESS
#endif

#if (defined(JUTRANS_FIREWALL_IMPLEMENTATION) || \
    defined(JUTRANS_IMPLEMENTATION)) && \
    !defined(JUTRANS_FIREWALL_DECLARATIONS_IN_PROGRESS)
#ifndef JUTRANS_FIREWALL_IMPLEMENTATION_INCLUDED
#define JUTRANS_FIREWALL_IMPLEMENTATION_INCLUDED

#include <stdlib.h>
#include <string.h>

#define JUTRANS_FIREWALL_COUNT(values) \
    (sizeof(values) / sizeof((values)[0]))

typedef struct jutrans_firewall_match {
    char source_address[19];
    char destination_address[19];
    int protocol;
    int source_port;
    int destination_port;
    int has_source_port;
    int has_destination_port;
} jutrans_firewall_match;

typedef struct jutrans_firewall_term {
    char *name;
    jutrans_firewall_terminal_action action;
    jutrans_firewall_match match;
} jutrans_firewall_term;

struct jutrans_firewall {
    char *filter_name;
    char *attachment_interface_name;
    jutrans_firewall_term *terms;
    size_t term_count;
};

static const juconf_node_validation_desc
    jutrans_firewall_required_validation = {
        .abi_version = JUCONF_ABI_VERSION,
        .required = true
    };

static char *jutrans_firewall_copy_string(const char *value)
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

static int jutrans_firewall_is_ascii_letter(char value)
{
    return (value >= 'A' && value <= 'Z') ||
        (value >= 'a' && value <= 'z');
}

static int jutrans_firewall_is_ascii_digit(char value)
{
    return value >= '0' && value <= '9';
}

static int jutrans_firewall_valid_name(
    const char *value,
    size_t length,
    size_t maximum_length)
{
    size_t index;

    if (value == NULL || length == 0 || length > maximum_length) {
        return 0;
    }
    if (!jutrans_firewall_is_ascii_letter(value[0]) &&
        !jutrans_firewall_is_ascii_digit(value[0]) &&
        value[0] != '_') {
        return 0;
    }
    for (index = 1; index < length; index++) {
        if (!jutrans_firewall_is_ascii_letter(value[index]) &&
            !jutrans_firewall_is_ascii_digit(value[index]) &&
            value[index] != '_' &&
            value[index] != '.' &&
            value[index] != '-') {
            return 0;
        }
    }
    return 1;
}

#define JUTRANS_FIREWALL_FRAGMENT_IMPLEMENTATION
#include <jutrans/firewall/actions.h>
#include <jutrans/firewall/match.h>
#include <jutrans/firewall/terms.h>
#include <jutrans/firewall/filters.h>
#include <jutrans/firewall/attachments.h>
#undef JUTRANS_FIREWALL_FRAGMENT_IMPLEMENTATION

static const juconf_node_desc jutrans_firewall_root_children[] = {
    jutrans_firewall_firewall_desc,
    jutrans_firewall_interfaces_desc
};
static const juconf_node_desc jutrans_firewall_root_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "root",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_root_children,
    .child_count = JUTRANS_FIREWALL_COUNT(jutrans_firewall_root_children)
};
static const juconf_schema_desc jutrans_firewall_schema = {
    .abi_version = JUCONF_ABI_VERSION,
    .identifier = "jutrans.basic-firewall-profile",
    .configuration_schema_version = 1,
    .root = &jutrans_firewall_root_desc
};

JUTRANS_API jutrans_firewall *jutrans_firewall_parse(
    const char *configuration_json,
    size_t length,
    jutrans_result **error)
{
    juconf_tree *tree;
    juconf_path *root_path;
    juconf_path *firewall_path;
    juconf_path *family_path;
    juconf_path *inet_path;
    juconf_path *filters_path;
    juconf_path *filter_path;
    juconf_path *filter_name_path;
    juconf_path *terms_path;
    const char *filter_name;
    jutrans_firewall *firewall;
    int success;

    if (error != NULL) {
        *error = NULL;
    }
    tree = jutrans_config_parse(
        &jutrans_firewall_schema,
        configuration_json,
        length,
        error);
    if (tree == NULL) {
        return NULL;
    }

    firewall = (jutrans_firewall *)calloc(1, sizeof(*firewall));
    if (firewall == NULL) {
        juconf_tree_destroy(tree);
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate firewall model",
            NULL);
        return NULL;
    }

    root_path = NULL;
    firewall_path = NULL;
    family_path = NULL;
    inet_path = NULL;
    filters_path = NULL;
    filter_path = NULL;
    filter_name_path = NULL;
    terms_path = NULL;
    success = 0;

    root_path = juconf_path_create("", 0, NULL);
    if (root_path == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate configuration path",
            NULL);
        goto cleanup;
    }
    firewall_path = jutrans_config_append_path(
        root_path,
        "firewall",
        error);
    if (firewall_path == NULL) {
        goto cleanup;
    }
    family_path = jutrans_config_append_path(
        firewall_path,
        "family",
        error);
    if (family_path == NULL) {
        goto cleanup;
    }
    inet_path = jutrans_config_append_path(
        family_path,
        "inet",
        error);
    if (inet_path == NULL) {
        goto cleanup;
    }
    filters_path = jutrans_config_append_path(
        inet_path,
        "filter",
        error);
    if (filters_path == NULL) {
        goto cleanup;
    }
    if (juconf_tree_child_count(tree, filters_path, NULL) != 1) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "filter must contain exactly one Filter",
            juconf_path_text(filters_path));
        goto cleanup;
    }
    filter_name = juconf_tree_child_name_at(tree, filters_path, 0);
    if (filter_name == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated Filter identity is unavailable",
            juconf_path_text(filters_path));
        goto cleanup;
    }
    filter_path = jutrans_config_append_path(
        filters_path,
        filter_name,
        error);
    if (filter_path == NULL) {
        goto cleanup;
    }
    filter_name_path = jutrans_config_append_path(
        filter_path,
        "name",
        error);
    if (filter_name_path == NULL) {
        goto cleanup;
    }
    if (!jutrans_firewall_valid_name(
            filter_name,
            strlen(filter_name),
            20)) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Filter name is invalid",
            juconf_path_text(filter_name_path));
        goto cleanup;
    }
    firewall->filter_name = jutrans_firewall_copy_string(filter_name);
    if (firewall->filter_name == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to retain Filter name",
            NULL);
        goto cleanup;
    }

    terms_path = jutrans_config_append_path(
        filter_path,
        "term",
        error);
    if (terms_path == NULL ||
        !jutrans_firewall_parse_terms(
            tree,
            terms_path,
            firewall,
            error)) {
        goto cleanup;
    }
    if (!jutrans_firewall_parse_attachment(
            tree,
            root_path,
            firewall->filter_name,
            &firewall->attachment_interface_name,
            error)) {
        goto cleanup;
    }
    success = 1;

cleanup:
    juconf_path_destroy(terms_path);
    juconf_path_destroy(filter_name_path);
    juconf_path_destroy(filter_path);
    juconf_path_destroy(filters_path);
    juconf_path_destroy(inet_path);
    juconf_path_destroy(family_path);
    juconf_path_destroy(firewall_path);
    juconf_path_destroy(root_path);
    juconf_tree_destroy(tree);
    if (!success) {
        jutrans_firewall_destroy(firewall);
        return NULL;
    }
    return firewall;
}

JUTRANS_API void jutrans_firewall_destroy(jutrans_firewall *firewall)
{
    size_t index;

    if (firewall == NULL) {
        return;
    }
    for (index = 0; index < firewall->term_count; index++) {
        free(firewall->terms[index].name);
    }
    free(firewall->terms);
    free(firewall->filter_name);
    free(firewall->attachment_interface_name);
    free(firewall);
}

#endif
#endif
