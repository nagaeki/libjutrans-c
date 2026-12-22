#ifndef JUTRANS_FIREWALL_FILTERS_H
#define JUTRANS_FIREWALL_FILTERS_H

#include <jutrans/firewall.h>

#ifdef __cplusplus
extern "C" {
#endif

JUTRANS_API const char *jutrans_firewall_filter_name(
    const jutrans_firewall *firewall);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_FIREWALL_FRAGMENT_IMPLEMENTATION)
#ifndef JUTRANS_FIREWALL_FILTERS_IMPLEMENTATION_INCLUDED
#define JUTRANS_FIREWALL_FILTERS_IMPLEMENTATION_INCLUDED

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

JUTRANS_API const char *jutrans_firewall_filter_name(
    const jutrans_firewall *firewall)
{
    if (firewall == NULL) {
        return NULL;
    }
    return firewall->filter_name;
}

#endif
#endif
