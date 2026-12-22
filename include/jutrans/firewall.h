#ifndef JUTRANS_FIREWALL_H
#define JUTRANS_FIREWALL_H

#include <jutrans/config.h>
#include <jutrans/result.h>

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jutrans_firewall jutrans_firewall;

typedef enum jutrans_firewall_terminal_action {
    JUTRANS_FIREWALL_TERMINAL_ACTION_ACCEPT = 1,
    JUTRANS_FIREWALL_TERMINAL_ACTION_DISCARD = 2,
    JUTRANS_FIREWALL_TERMINAL_ACTION_REJECT = 3
} jutrans_firewall_terminal_action;

typedef struct jutrans_firewall_match_conditions {
    uint32_t abi_version;
    size_t struct_size;
    const char *source_address;
    const char *destination_address;
    const char *protocol;
    int source_port;
    int destination_port;
} jutrans_firewall_match_conditions;

JUTRANS_API jutrans_firewall *jutrans_firewall_parse(
    const char *configuration_json,
    size_t length,
    jutrans_result **error);
JUTRANS_API const char *jutrans_firewall_filter_name(
    const jutrans_firewall *firewall);
JUTRANS_API const char *jutrans_firewall_interface_name(
    const jutrans_firewall *firewall);
JUTRANS_API size_t jutrans_firewall_term_count(
    const jutrans_firewall *firewall);
JUTRANS_API const char *jutrans_firewall_term_name(
    const jutrans_firewall *firewall,
    size_t index);
JUTRANS_API jutrans_firewall_terminal_action
jutrans_firewall_term_get_action(
    const jutrans_firewall *firewall,
    size_t index);
/*
 * The caller initializes abi_version to JUTRANS_ABI_VERSION and struct_size to
 * sizeof(*conditions) before passing the descriptor.
 */
JUTRANS_API int jutrans_firewall_term_get_matches(
    const jutrans_firewall *firewall,
    size_t index,
    jutrans_firewall_match_conditions *conditions);
JUTRANS_API void jutrans_firewall_destroy(jutrans_firewall *firewall);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_FIREWALL_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_FIREWALL_IMPLEMENTATION_INCLUDED
#define JUTRANS_FIREWALL_IMPLEMENTATION_INCLUDED

#include <arpa/inet.h>

#include <stdio.h>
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
    char *interface_name;
    jutrans_firewall_term *terms;
    size_t term_count;
};

static const juconf_node_validation_desc
    jutrans_firewall_required_validation = {
        .abi_version = JUCONF_ABI_VERSION,
        .required = true
    };

static const juconf_constraint_desc
    jutrans_firewall_single_filter_constraints[] = {
        {
            .abi_version = JUCONF_ABI_VERSION,
            .kind = JUCONF_CONSTRAINT_LIST_MIN_ITEMS,
            .value.count = 1
        },
        {
            .abi_version = JUCONF_ABI_VERSION,
            .kind = JUCONF_CONSTRAINT_LIST_MAX_ITEMS,
            .value.count = 1
        }
    };
static const juconf_node_validation_desc
    jutrans_firewall_single_filter_validation = {
        .abi_version = JUCONF_ABI_VERSION,
        .required = true,
        .constraints = jutrans_firewall_single_filter_constraints,
        .constraint_count =
            JUTRANS_FIREWALL_COUNT(jutrans_firewall_single_filter_constraints)
    };
static const juconf_constraint_desc
    jutrans_firewall_terms_constraints[] = {
        {
            .abi_version = JUCONF_ABI_VERSION,
            .kind = JUCONF_CONSTRAINT_LIST_MIN_ITEMS,
            .value.count = 1
        }
    };
static const juconf_node_validation_desc
    jutrans_firewall_terms_validation = {
        .abi_version = JUCONF_ABI_VERSION,
        .required = true,
        .constraints = jutrans_firewall_terms_constraints,
        .constraint_count =
            JUTRANS_FIREWALL_COUNT(jutrans_firewall_terms_constraints)
    };
static const juconf_constraint_desc
    jutrans_firewall_single_interface_constraints[] = {
        {
            .abi_version = JUCONF_ABI_VERSION,
            .kind = JUCONF_CONSTRAINT_LIST_MIN_ITEMS,
            .value.count = 1
        },
        {
            .abi_version = JUCONF_ABI_VERSION,
            .kind = JUCONF_CONSTRAINT_LIST_MAX_ITEMS,
            .value.count = 1
        }
    };
static const juconf_node_validation_desc
    jutrans_firewall_single_interface_validation = {
        .abi_version = JUCONF_ABI_VERSION,
        .required = true,
        .constraints = jutrans_firewall_single_interface_constraints,
        .constraint_count = JUTRANS_FIREWALL_COUNT(
            jutrans_firewall_single_interface_constraints)
    };
static const juconf_constraint_desc
    jutrans_firewall_single_unit_constraints[] = {
        {
            .abi_version = JUCONF_ABI_VERSION,
            .kind = JUCONF_CONSTRAINT_LIST_MIN_ITEMS,
            .value.count = 1
        },
        {
            .abi_version = JUCONF_ABI_VERSION,
            .kind = JUCONF_CONSTRAINT_LIST_MAX_ITEMS,
            .value.count = 1
        }
    };
static const juconf_node_validation_desc
    jutrans_firewall_single_unit_validation = {
        .abi_version = JUCONF_ABI_VERSION,
        .required = true,
        .constraints = jutrans_firewall_single_unit_constraints,
        .constraint_count =
            JUTRANS_FIREWALL_COUNT(jutrans_firewall_single_unit_constraints)
    };

static const juconf_node_desc jutrans_firewall_source_address_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "source-address",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING
};
static const juconf_node_desc jutrans_firewall_destination_address_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "destination-address",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING
};
static const juconf_node_desc jutrans_firewall_protocol_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "protocol",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING
};
static const juconf_node_desc jutrans_firewall_source_port_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "source-port",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_INT64
};
static const juconf_node_desc jutrans_firewall_destination_port_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "destination-port",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_INT64
};
static const juconf_node_desc jutrans_firewall_from_children[] = {
    jutrans_firewall_source_address_desc,
    jutrans_firewall_destination_address_desc,
    jutrans_firewall_protocol_desc,
    jutrans_firewall_source_port_desc,
    jutrans_firewall_destination_port_desc
};
static const juconf_node_desc jutrans_firewall_from_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "from",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_from_children,
    .child_count = JUTRANS_FIREWALL_COUNT(jutrans_firewall_from_children)
};

static const juconf_node_desc jutrans_firewall_accept_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "accept",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_BOOL
};
static const juconf_node_desc jutrans_firewall_discard_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "discard",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_BOOL
};
static const juconf_node_desc jutrans_firewall_reject_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "reject",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_BOOL
};
static const juconf_node_desc jutrans_firewall_then_children[] = {
    jutrans_firewall_accept_desc,
    jutrans_firewall_discard_desc,
    jutrans_firewall_reject_desc
};
static const juconf_node_desc jutrans_firewall_then_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "then",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_then_children,
    .child_count = JUTRANS_FIREWALL_COUNT(jutrans_firewall_then_children),
    .validation = &jutrans_firewall_required_validation
};

static const juconf_node_desc jutrans_firewall_term_name_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "name",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING,
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_term_children[] = {
    jutrans_firewall_term_name_desc,
    jutrans_firewall_from_desc,
    jutrans_firewall_then_desc
};
static const juconf_node_desc jutrans_firewall_term_item_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "term",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_term_children,
    .child_count = JUTRANS_FIREWALL_COUNT(jutrans_firewall_term_children)
};
static const juconf_node_desc jutrans_firewall_term_list_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "term",
    .kind = JUCONF_NODE_LIST,
    .list_item = &jutrans_firewall_term_item_desc,
    .identity_leaf = "name",
    .validation = &jutrans_firewall_terms_validation
};

static const juconf_node_desc jutrans_firewall_filter_name_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "name",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING,
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_filter_children[] = {
    jutrans_firewall_filter_name_desc,
    jutrans_firewall_term_list_desc
};
static const juconf_node_desc jutrans_firewall_filter_item_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "filter",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_filter_children,
    .child_count = JUTRANS_FIREWALL_COUNT(jutrans_firewall_filter_children)
};
static const juconf_node_desc jutrans_firewall_filter_list_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "filter",
    .kind = JUCONF_NODE_LIST,
    .list_item = &jutrans_firewall_filter_item_desc,
    .identity_leaf = "name",
    .validation = &jutrans_firewall_single_filter_validation
};
static const juconf_node_desc jutrans_firewall_firewall_inet_children[] = {
    jutrans_firewall_filter_list_desc
};
static const juconf_node_desc jutrans_firewall_firewall_inet_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "inet",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_firewall_inet_children,
    .child_count =
        JUTRANS_FIREWALL_COUNT(jutrans_firewall_firewall_inet_children),
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_firewall_family_children[] = {
    jutrans_firewall_firewall_inet_desc
};
static const juconf_node_desc jutrans_firewall_firewall_family_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "family",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_firewall_family_children,
    .child_count =
        JUTRANS_FIREWALL_COUNT(jutrans_firewall_firewall_family_children),
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_firewall_children[] = {
    jutrans_firewall_firewall_family_desc
};
static const juconf_node_desc jutrans_firewall_firewall_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "firewall",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_firewall_children,
    .child_count =
        JUTRANS_FIREWALL_COUNT(jutrans_firewall_firewall_children),
    .validation = &jutrans_firewall_required_validation
};

static const juconf_node_desc jutrans_firewall_input_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "input",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING,
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc
    jutrans_firewall_ingress_filter_children[] = {
        jutrans_firewall_input_desc
    };
static const juconf_node_desc jutrans_firewall_ingress_filter_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "filter",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_ingress_filter_children,
    .child_count = JUTRANS_FIREWALL_COUNT(
        jutrans_firewall_ingress_filter_children),
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_interface_inet_children[] = {
    jutrans_firewall_ingress_filter_desc
};
static const juconf_node_desc jutrans_firewall_interface_inet_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "inet",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_interface_inet_children,
    .child_count =
        JUTRANS_FIREWALL_COUNT(jutrans_firewall_interface_inet_children),
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_interface_family_children[] = {
    jutrans_firewall_interface_inet_desc
};
static const juconf_node_desc jutrans_firewall_interface_family_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "family",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_interface_family_children,
    .child_count =
        JUTRANS_FIREWALL_COUNT(jutrans_firewall_interface_family_children),
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_unit_name_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "name",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING,
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_unit_children[] = {
    jutrans_firewall_unit_name_desc,
    jutrans_firewall_interface_family_desc
};
static const juconf_node_desc jutrans_firewall_unit_item_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "unit",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_unit_children,
    .child_count = JUTRANS_FIREWALL_COUNT(jutrans_firewall_unit_children)
};
static const juconf_node_desc jutrans_firewall_unit_list_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "unit",
    .kind = JUCONF_NODE_LIST,
    .list_item = &jutrans_firewall_unit_item_desc,
    .identity_leaf = "name",
    .validation = &jutrans_firewall_single_unit_validation
};
static const juconf_node_desc jutrans_firewall_interface_name_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "name",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING,
    .validation = &jutrans_firewall_required_validation
};
static const juconf_node_desc jutrans_firewall_interface_children[] = {
    jutrans_firewall_interface_name_desc,
    jutrans_firewall_unit_list_desc
};
static const juconf_node_desc jutrans_firewall_interface_item_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "interface",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_interface_children,
    .child_count =
        JUTRANS_FIREWALL_COUNT(jutrans_firewall_interface_children)
};
static const juconf_node_desc jutrans_firewall_interface_list_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "interface",
    .kind = JUCONF_NODE_LIST,
    .list_item = &jutrans_firewall_interface_item_desc,
    .identity_leaf = "name",
    .validation = &jutrans_firewall_single_interface_validation
};
static const juconf_node_desc jutrans_firewall_interfaces_children[] = {
    jutrans_firewall_interface_list_desc
};
static const juconf_node_desc jutrans_firewall_interfaces_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "interfaces",
    .kind = JUCONF_NODE_OBJECT,
    .children = jutrans_firewall_interfaces_children,
    .child_count =
        JUTRANS_FIREWALL_COUNT(jutrans_firewall_interfaces_children),
    .validation = &jutrans_firewall_required_validation
};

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

static void jutrans_firewall_report(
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

static void jutrans_firewall_report_juconf(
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

static juconf_path *jutrans_firewall_append_path(
    const juconf_path *parent,
    const char *segment,
    jutrans_result **error)
{
    size_t count;
    const char **segments;
    juconf_result *shared_error;
    juconf_path *path;
    size_t index;

    count = juconf_path_segment_count(parent);
    if (count == (size_t)-1 ||
        count + 1 > (size_t)-1 / sizeof(*segments)) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate configuration path",
            NULL);
        return NULL;
    }
    segments = (const char **)malloc((count + 1) * sizeof(*segments));
    if (segments == NULL) {
        jutrans_firewall_report(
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
            jutrans_firewall_report_juconf(error, shared_error);
            juconf_result_destroy(shared_error);
        } else {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INTERNAL_ERROR,
                "Unable to allocate configuration path",
                NULL);
        }
    }
    return path;
}

static const juconf_value *jutrans_firewall_value_at(
    const juconf_tree *tree,
    const juconf_path *path,
    juconf_leaf_type expected_type,
    jutrans_result **error)
{
    const juconf_value *value;

    value = juconf_tree_get(tree, path, NULL);
    if (value == NULL || juconf_value_type(value) != expected_type) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated configuration tree is inconsistent",
            juconf_path_text(path));
        return NULL;
    }
    return value;
}

static int jutrans_firewall_read_string(
    const juconf_tree *tree,
    const juconf_path *path,
    const char **value,
    size_t *length,
    jutrans_result **error)
{
    const juconf_value *scalar;

    scalar = jutrans_firewall_value_at(
        tree,
        path,
        JUCONF_LEAF_STRING,
        error);
    if (scalar == NULL) {
        return 0;
    }
    *value = juconf_value_as_string(scalar, length);
    if (*value == NULL || length == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated configuration string is unavailable",
            juconf_path_text(path));
        return 0;
    }
    return 1;
}

static int jutrans_firewall_read_bool(
    const juconf_tree *tree,
    const juconf_path *path,
    int *value,
    jutrans_result **error)
{
    const juconf_value *scalar;

    scalar = jutrans_firewall_value_at(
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

static int jutrans_firewall_read_int64(
    const juconf_tree *tree,
    const juconf_path *path,
    int64_t *value,
    jutrans_result **error)
{
    const juconf_value *scalar;

    scalar = jutrans_firewall_value_at(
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

static int jutrans_firewall_parse_ipv4_cidr(
    const char *value,
    size_t length,
    char output[19])
{
    const char *slash;
    size_t address_length;
    size_t prefix_length;
    size_t index;
    int prefix;
    struct in_addr address;
    uint32_t host_order;
    uint32_t mask;
    struct in_addr network;
    char address_text[16];
    char network_text[INET_ADDRSTRLEN];

    slash = (const char *)memchr(value, '/', length);
    if (slash == NULL) {
        address_length = length;
        prefix = 32;
    } else {
        address_length = (size_t)(slash - value);
        prefix_length = length - address_length - 1;
        if (address_length == 0 || address_length > 15 ||
            prefix_length == 0 || prefix_length > 2) {
            return 0;
        }
        if (memchr(slash + 1, '/', prefix_length) != NULL) {
            return 0;
        }
        prefix = 0;
        for (index = 0; index < prefix_length; index++) {
            char digit;

            digit = slash[1 + index];
            if (digit < '0' || digit > '9') {
                return 0;
            }
            prefix = prefix * 10 + (digit - '0');
        }
        if (prefix < 0 || prefix > 32) {
            return 0;
        }
    }

    if (address_length == 0 || address_length > 15) {
        return 0;
    }
    memcpy(address_text, value, address_length);
    address_text[address_length] = '\0';

    if (inet_pton(AF_INET, address_text, &address) != 1) {
        return 0;
    }

    host_order = (uint32_t)ntohl(address.s_addr);
    mask = prefix == 0 ? 0u : (0xFFFFFFFFu << (32 - prefix));
    network.s_addr = htonl(host_order & mask);
    if (inet_ntop(AF_INET, &network, network_text, sizeof(network_text)) ==
        NULL) {
        return 0;
    }
    snprintf(output, 19, "%s/%d", network_text, prefix);
    return 1;
}

static int jutrans_firewall_parse_address(
    const juconf_tree *tree,
    const juconf_path *from_path,
    const char *key,
    const char *message,
    char output[19],
    jutrans_result **error)
{
    juconf_path *path;
    const char *value;
    size_t length;
    int success;

    path = jutrans_firewall_append_path(from_path, key, error);
    if (path == NULL) {
        return 0;
    }
    success = 1;
    if (juconf_tree_contains(tree, path)) {
        if (!jutrans_firewall_read_string(
                tree,
                path,
                &value,
                &length,
                error)) {
            success = 0;
        } else if (strlen(value) != length ||
                   !jutrans_firewall_parse_ipv4_cidr(
                       value,
                       length,
                       output)) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                message,
                juconf_path_text(path));
            success = 0;
        }
    }
    juconf_path_destroy(path);
    return success;
}

static int jutrans_firewall_parse_port(
    const juconf_tree *tree,
    const juconf_path *from_path,
    const char *key,
    const char *message,
    int *output,
    int *present,
    jutrans_result **error)
{
    juconf_path *path;
    int64_t value;
    int success;

    path = jutrans_firewall_append_path(from_path, key, error);
    if (path == NULL) {
        return 0;
    }
    *present = juconf_tree_contains(tree, path) ? 1 : 0;
    success = 1;
    if (*present) {
        if (!jutrans_firewall_read_int64(tree, path, &value, error)) {
            success = 0;
        } else if (value < 1 || value > 65535) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                message,
                juconf_path_text(path));
            success = 0;
        } else {
            *output = (int)value;
        }
    }
    juconf_path_destroy(path);
    return success;
}

static int jutrans_firewall_parse_match(
    const juconf_tree *tree,
    const juconf_path *from_path,
    jutrans_firewall_match *match,
    jutrans_result **error)
{
    juconf_path *protocol_path;
    juconf_path *port_path;
    const char *protocol;
    size_t protocol_length;
    int success;

    memset(match, 0, sizeof(*match));
    if (juconf_tree_child_count(tree, from_path, NULL) == 0) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "from must contain at least one Match Condition",
            juconf_path_text(from_path));
        return 0;
    }
    if (!jutrans_firewall_parse_address(
            tree,
            from_path,
            "source-address",
            "source-address must be an IPv4 address or prefix",
            match->source_address,
            error) ||
        !jutrans_firewall_parse_address(
            tree,
            from_path,
            "destination-address",
            "destination-address must be an IPv4 address or prefix",
            match->destination_address,
            error)) {
        return 0;
    }

    protocol_path = jutrans_firewall_append_path(
        from_path,
        "protocol",
        error);
    if (protocol_path == NULL) {
        return 0;
    }
    success = 1;
    if (juconf_tree_contains(tree, protocol_path)) {
        if (!jutrans_firewall_read_string(
                tree,
                protocol_path,
                &protocol,
                &protocol_length,
                error)) {
            success = 0;
        } else if (strlen(protocol) != protocol_length) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "protocol must be a string without NUL bytes",
                juconf_path_text(protocol_path));
            success = 0;
        } else if (strcmp(protocol, "tcp") == 0) {
            match->protocol = 1;
        } else if (strcmp(protocol, "udp") == 0) {
            match->protocol = 2;
        } else {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
                "protocol is not supported",
                juconf_path_text(protocol_path));
            success = 0;
        }
    }
    juconf_path_destroy(protocol_path);
    if (!success) {
        return 0;
    }

    if (!jutrans_firewall_parse_port(
            tree,
            from_path,
            "source-port",
            "source-port must be an integer from 1 through 65535",
            &match->source_port,
            &match->has_source_port,
            error) ||
        !jutrans_firewall_parse_port(
            tree,
            from_path,
            "destination-port",
            "destination-port must be an integer from 1 through 65535",
            &match->destination_port,
            &match->has_destination_port,
            error)) {
        return 0;
    }

    if (match->has_source_port && match->protocol == 0) {
        port_path = jutrans_firewall_append_path(
            from_path,
            "source-port",
            error);
        if (port_path == NULL) {
            return 0;
        }
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "source-port requires protocol",
            juconf_path_text(port_path));
        juconf_path_destroy(port_path);
        return 0;
    }
    if (match->has_destination_port && match->protocol == 0) {
        port_path = jutrans_firewall_append_path(
            from_path,
            "destination-port",
            error);
        if (port_path == NULL) {
            return 0;
        }
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "destination-port requires protocol",
            juconf_path_text(port_path));
        juconf_path_destroy(port_path);
        return 0;
    }
    return 1;
}

static int jutrans_firewall_parse_action(
    const juconf_tree *tree,
    const juconf_path *then_path,
    jutrans_firewall_terminal_action *action,
    jutrans_result **error)
{
    static const char *const action_names[] = {
        "accept",
        "discard",
        "reject"
    };
    juconf_path *path;
    int boolean;
    size_t index;

    if (juconf_tree_child_count(tree, then_path, NULL) != 1) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "then must contain exactly one Terminal Action",
            juconf_path_text(then_path));
        return 0;
    }

    for (index = 0;
         index < JUTRANS_FIREWALL_COUNT(action_names);
         index++) {
        path = jutrans_firewall_append_path(
            then_path,
            action_names[index],
            error);
        if (path == NULL) {
            return 0;
        }
        if (!juconf_tree_contains(tree, path)) {
            juconf_path_destroy(path);
            continue;
        }
        if (!jutrans_firewall_read_bool(tree, path, &boolean, error)) {
            juconf_path_destroy(path);
            return 0;
        }
        if (!boolean) {
            char message[64];

            snprintf(
                message,
                sizeof(message),
                "%s must be true",
                action_names[index]);
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                message,
                juconf_path_text(path));
            juconf_path_destroy(path);
            return 0;
        }
        if (index == 0) {
            *action = JUTRANS_FIREWALL_TERMINAL_ACTION_ACCEPT;
            juconf_path_destroy(path);
            return 1;
        }
        if (index == 1) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
                "discard is not supported in this accept-only profile",
                juconf_path_text(path));
        } else {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
                "reject is not supported in this accept-only profile",
                juconf_path_text(path));
        }
        juconf_path_destroy(path);
        return 0;
    }

    jutrans_firewall_report(
        error,
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        "Terminal Action is missing",
        juconf_path_text(then_path));
    return 0;
}

static int jutrans_firewall_parse_terms(
    const juconf_tree *tree,
    const juconf_path *terms_path,
    jutrans_firewall *firewall,
    jutrans_result **error)
{
    size_t term_count;
    size_t index;
    juconf_path *term_path;
    juconf_path *from_path;
    juconf_path *then_path;
    const char *name;

    term_count = juconf_tree_child_count(tree, terms_path, NULL);
    if (term_count == 0) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Filter must contain at least one Term",
            juconf_path_text(terms_path));
        return 0;
    }
    firewall->terms = (jutrans_firewall_term *)calloc(
        term_count,
        sizeof(*firewall->terms));
    if (firewall->terms == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate firewall terms",
            NULL);
        return 0;
    }

    for (index = 0; index < term_count; index++) {
        name = juconf_tree_child_name_at(tree, terms_path, index);
        if (name == NULL) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INTERNAL_ERROR,
                "Validated Term identity is unavailable",
                juconf_path_text(terms_path));
            return 0;
        }
        term_path = jutrans_firewall_append_path(
            terms_path,
            name,
            error);
        if (term_path == NULL) {
            return 0;
        }
        firewall->terms[index].name = jutrans_firewall_copy_string(name);
        if (firewall->terms[index].name == NULL) {
            juconf_path_destroy(term_path);
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INTERNAL_ERROR,
                "Unable to retain Term name",
                NULL);
            return 0;
        }
        firewall->term_count++;

        from_path = jutrans_firewall_append_path(
            term_path,
            "from",
            error);
        if (from_path == NULL) {
            juconf_path_destroy(term_path);
            return 0;
        }
        if (juconf_tree_contains(tree, from_path) &&
            !jutrans_firewall_parse_match(
                tree,
                from_path,
                &firewall->terms[index].match,
                error)) {
            juconf_path_destroy(from_path);
            juconf_path_destroy(term_path);
            return 0;
        }
        juconf_path_destroy(from_path);

        then_path = jutrans_firewall_append_path(
            term_path,
            "then",
            error);
        if (then_path == NULL) {
            juconf_path_destroy(term_path);
            return 0;
        }
        if (!jutrans_firewall_parse_action(
                tree,
                then_path,
                &firewall->terms[index].action,
                error)) {
            juconf_path_destroy(then_path);
            juconf_path_destroy(term_path);
            return 0;
        }
        juconf_path_destroy(then_path);
        juconf_path_destroy(term_path);
    }
    return 1;
}

static int jutrans_firewall_parse_attachment(
    const juconf_tree *tree,
    const juconf_path *root_path,
    const char *filter_name,
    char **interface_name,
    jutrans_result **error)
{
    juconf_path *interfaces_path;
    juconf_path *interfaces_list_path;
    juconf_path *interface_path;
    juconf_path *interface_name_path;
    juconf_path *units_path;
    juconf_path *unit_path;
    juconf_path *unit_name_path;
    juconf_path *family_path;
    juconf_path *inet_path;
    juconf_path *filter_path;
    juconf_path *input_path;
    const char *name;
    const char *unit_name;
    const char *input_name;
    size_t input_length;
    int success;

    interfaces_path = NULL;
    interfaces_list_path = NULL;
    interface_path = NULL;
    interface_name_path = NULL;
    units_path = NULL;
    unit_path = NULL;
    unit_name_path = NULL;
    family_path = NULL;
    inet_path = NULL;
    filter_path = NULL;
    input_path = NULL;
    success = 0;

    interfaces_path = jutrans_firewall_append_path(
        root_path,
        "interfaces",
        error);
    if (interfaces_path == NULL) {
        goto cleanup;
    }
    interfaces_list_path = jutrans_firewall_append_path(
        interfaces_path,
        "interface",
        error);
    if (interfaces_list_path == NULL) {
        goto cleanup;
    }
    if (juconf_tree_child_count(tree, interfaces_list_path, NULL) != 1) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "interfaces.interface must contain exactly one interface",
            juconf_path_text(interfaces_list_path));
        goto cleanup;
    }
    name = juconf_tree_child_name_at(tree, interfaces_list_path, 0);
    if (name == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated interface identity is unavailable",
            juconf_path_text(interfaces_list_path));
        goto cleanup;
    }
    interface_path = jutrans_firewall_append_path(
        interfaces_list_path,
        name,
        error);
    if (interface_path == NULL) {
        goto cleanup;
    }
    interface_name_path = jutrans_firewall_append_path(
        interface_path,
        "name",
        error);
    if (interface_name_path == NULL) {
        goto cleanup;
    }
    if (!jutrans_firewall_valid_name(name, strlen(name), 15)) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Interface name is invalid",
            juconf_path_text(interface_name_path));
        goto cleanup;
    }
    *interface_name = jutrans_firewall_copy_string(name);
    if (*interface_name == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to retain interface name",
            NULL);
        goto cleanup;
    }

    units_path = jutrans_firewall_append_path(
        interface_path,
        "unit",
        error);
    if (units_path == NULL) {
        goto cleanup;
    }
    if (juconf_tree_child_count(tree, units_path, NULL) != 1) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "unit must contain exactly one unit",
            juconf_path_text(units_path));
        goto cleanup;
    }
    unit_name = juconf_tree_child_name_at(tree, units_path, 0);
    if (unit_name == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated unit identity is unavailable",
            juconf_path_text(units_path));
        goto cleanup;
    }
    unit_path = jutrans_firewall_append_path(
        units_path,
        unit_name,
        error);
    if (unit_path == NULL) {
        goto cleanup;
    }
    unit_name_path = jutrans_firewall_append_path(
        unit_path,
        "name",
        error);
    if (unit_name_path == NULL) {
        goto cleanup;
    }
    if (strcmp(unit_name, "0") != 0) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "Only unit name 0 is supported",
            juconf_path_text(unit_name_path));
        goto cleanup;
    }

    family_path = jutrans_firewall_append_path(
        unit_path,
        "family",
        error);
    if (family_path == NULL) {
        goto cleanup;
    }
    inet_path = jutrans_firewall_append_path(
        family_path,
        "inet",
        error);
    if (inet_path == NULL) {
        goto cleanup;
    }
    filter_path = jutrans_firewall_append_path(
        inet_path,
        "filter",
        error);
    if (filter_path == NULL) {
        goto cleanup;
    }
    input_path = jutrans_firewall_append_path(
        filter_path,
        "input",
        error);
    if (input_path == NULL) {
        goto cleanup;
    }
    if (!jutrans_firewall_read_string(
            tree,
            input_path,
            &input_name,
            &input_length,
            error)) {
        goto cleanup;
    }
    if (strlen(input_name) != input_length ||
        strcmp(input_name, filter_name) != 0) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Ingress Filter Attachment references an unknown Filter",
            juconf_path_text(input_path));
        goto cleanup;
    }
    success = 1;

cleanup:
    juconf_path_destroy(input_path);
    juconf_path_destroy(filter_path);
    juconf_path_destroy(inet_path);
    juconf_path_destroy(family_path);
    juconf_path_destroy(unit_name_path);
    juconf_path_destroy(unit_path);
    juconf_path_destroy(units_path);
    juconf_path_destroy(interface_name_path);
    juconf_path_destroy(interface_path);
    juconf_path_destroy(interfaces_list_path);
    juconf_path_destroy(interfaces_path);
    return success;
}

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
        jutrans_firewall_report(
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
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate configuration path",
            NULL);
        goto cleanup;
    }
    firewall_path = jutrans_firewall_append_path(
        root_path,
        "firewall",
        error);
    if (firewall_path == NULL) {
        goto cleanup;
    }
    family_path = jutrans_firewall_append_path(
        firewall_path,
        "family",
        error);
    if (family_path == NULL) {
        goto cleanup;
    }
    inet_path = jutrans_firewall_append_path(
        family_path,
        "inet",
        error);
    if (inet_path == NULL) {
        goto cleanup;
    }
    filters_path = jutrans_firewall_append_path(
        inet_path,
        "filter",
        error);
    if (filters_path == NULL) {
        goto cleanup;
    }
    if (juconf_tree_child_count(tree, filters_path, NULL) != 1) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "filter must contain exactly one Filter",
            juconf_path_text(filters_path));
        goto cleanup;
    }
    filter_name = juconf_tree_child_name_at(tree, filters_path, 0);
    if (filter_name == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated Filter identity is unavailable",
            juconf_path_text(filters_path));
        goto cleanup;
    }
    filter_path = jutrans_firewall_append_path(
        filters_path,
        filter_name,
        error);
    if (filter_path == NULL) {
        goto cleanup;
    }
    filter_name_path = jutrans_firewall_append_path(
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
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Filter name is invalid",
            juconf_path_text(filter_name_path));
        goto cleanup;
    }
    firewall->filter_name = jutrans_firewall_copy_string(filter_name);
    if (firewall->filter_name == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to retain Filter name",
            NULL);
        goto cleanup;
    }

    terms_path = jutrans_firewall_append_path(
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
            &firewall->interface_name,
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

JUTRANS_API const char *jutrans_firewall_filter_name(
    const jutrans_firewall *firewall)
{
    if (firewall == NULL) {
        return NULL;
    }
    return firewall->filter_name;
}

JUTRANS_API const char *jutrans_firewall_interface_name(
    const jutrans_firewall *firewall)
{
    if (firewall == NULL) {
        return NULL;
    }
    return firewall->interface_name;
}

JUTRANS_API size_t jutrans_firewall_term_count(
    const jutrans_firewall *firewall)
{
    if (firewall == NULL) {
        return 0;
    }
    return firewall->term_count;
}

JUTRANS_API const char *jutrans_firewall_term_name(
    const jutrans_firewall *firewall,
    size_t index)
{
    if (firewall == NULL || index >= firewall->term_count) {
        return NULL;
    }
    return firewall->terms[index].name;
}

JUTRANS_API jutrans_firewall_terminal_action
jutrans_firewall_term_get_action(
    const jutrans_firewall *firewall,
    size_t index)
{
    if (firewall == NULL || index >= firewall->term_count) {
        return 0;
    }
    return firewall->terms[index].action;
}

JUTRANS_API int jutrans_firewall_term_get_matches(
    const jutrans_firewall *firewall,
    size_t index,
    jutrans_firewall_match_conditions *conditions)
{
    const jutrans_firewall_match *match;

    if (conditions == NULL ||
        conditions->abi_version != JUTRANS_ABI_VERSION ||
        conditions->struct_size < sizeof(*conditions) ||
        firewall == NULL ||
        index >= firewall->term_count) {
        return 0;
    }

    match = &firewall->terms[index].match;
    conditions->source_address = match->source_address[0] == '\0'
        ? NULL
        : match->source_address;
    conditions->destination_address = match->destination_address[0] == '\0'
        ? NULL
        : match->destination_address;
    conditions->protocol = NULL;
    if (match->protocol == 1) {
        conditions->protocol = "tcp";
    } else if (match->protocol == 2) {
        conditions->protocol = "udp";
    }
    conditions->source_port = match->has_source_port
        ? match->source_port
        : 0;
    conditions->destination_port = match->has_destination_port
        ? match->destination_port
        : 0;
    return 1;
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
    free(firewall->interface_name);
    free(firewall);
}

#endif
#endif
