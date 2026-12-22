#ifndef JUTRANS_FIREWALL_ATTACHMENTS_H
#define JUTRANS_FIREWALL_ATTACHMENTS_H

#include <jutrans/firewall.h>

#ifdef __cplusplus
extern "C" {
#endif

JUTRANS_API const char *jutrans_firewall_attachment_interface_name(
    const jutrans_firewall *firewall);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_FIREWALL_FRAGMENT_IMPLEMENTATION)
#ifndef JUTRANS_FIREWALL_ATTACHMENTS_IMPLEMENTATION_INCLUDED
#define JUTRANS_FIREWALL_ATTACHMENTS_IMPLEMENTATION_INCLUDED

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

    interfaces_path = jutrans_config_append_path(
        root_path,
        "interfaces",
        error);
    if (interfaces_path == NULL) {
        goto cleanup;
    }
    interfaces_list_path = jutrans_config_append_path(
        interfaces_path,
        "interface",
        error);
    if (interfaces_list_path == NULL) {
        goto cleanup;
    }
    if (juconf_tree_child_count(tree, interfaces_list_path, NULL) != 1) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "interfaces.interface must contain exactly one interface",
            juconf_path_text(interfaces_list_path));
        goto cleanup;
    }
    name = juconf_tree_child_name_at(tree, interfaces_list_path, 0);
    if (name == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated interface identity is unavailable",
            juconf_path_text(interfaces_list_path));
        goto cleanup;
    }
    interface_path = jutrans_config_append_path(
        interfaces_list_path,
        name,
        error);
    if (interface_path == NULL) {
        goto cleanup;
    }
    interface_name_path = jutrans_config_append_path(
        interface_path,
        "name",
        error);
    if (interface_name_path == NULL) {
        goto cleanup;
    }
    if (!jutrans_firewall_valid_name(name, strlen(name), 15)) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Interface name is invalid",
            juconf_path_text(interface_name_path));
        goto cleanup;
    }
    *interface_name = jutrans_firewall_copy_string(name);
    if (*interface_name == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to retain interface name",
            NULL);
        goto cleanup;
    }

    units_path = jutrans_config_append_path(
        interface_path,
        "unit",
        error);
    if (units_path == NULL) {
        goto cleanup;
    }
    if (juconf_tree_child_count(tree, units_path, NULL) != 1) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "unit must contain exactly one unit",
            juconf_path_text(units_path));
        goto cleanup;
    }
    unit_name = juconf_tree_child_name_at(tree, units_path, 0);
    if (unit_name == NULL) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Validated unit identity is unavailable",
            juconf_path_text(units_path));
        goto cleanup;
    }
    unit_path = jutrans_config_append_path(
        units_path,
        unit_name,
        error);
    if (unit_path == NULL) {
        goto cleanup;
    }
    unit_name_path = jutrans_config_append_path(
        unit_path,
        "name",
        error);
    if (unit_name_path == NULL) {
        goto cleanup;
    }
    if (strcmp(unit_name, "0") != 0) {
        jutrans_config_report(
            error,
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "Only unit name 0 is supported",
            juconf_path_text(unit_name_path));
        goto cleanup;
    }

    family_path = jutrans_config_append_path(
        unit_path,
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
    filter_path = jutrans_config_append_path(
        inet_path,
        "filter",
        error);
    if (filter_path == NULL) {
        goto cleanup;
    }
    input_path = jutrans_config_append_path(
        filter_path,
        "input",
        error);
    if (input_path == NULL) {
        goto cleanup;
    }
    if (!jutrans_config_read_string(
            tree,
            input_path,
            &input_name,
            &input_length,
            error)) {
        goto cleanup;
    }
    if (strlen(input_name) != input_length ||
        strcmp(input_name, filter_name) != 0) {
        jutrans_config_report(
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

JUTRANS_API const char *jutrans_firewall_attachment_interface_name(
    const jutrans_firewall *firewall)
{
    if (firewall == NULL) {
        return NULL;
    }
    return firewall->attachment_interface_name;
}

#endif
#endif
