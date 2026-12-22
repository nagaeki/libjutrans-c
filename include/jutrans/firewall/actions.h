#ifndef JUTRANS_FIREWALL_ACTIONS_H
#define JUTRANS_FIREWALL_ACTIONS_H

#include <jutrans/firewall.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum jutrans_firewall_terminal_action {
    JUTRANS_FIREWALL_TERMINAL_ACTION_ACCEPT = 1,
    JUTRANS_FIREWALL_TERMINAL_ACTION_DISCARD = 2,
    JUTRANS_FIREWALL_TERMINAL_ACTION_REJECT = 3
} jutrans_firewall_terminal_action;

JUTRANS_API jutrans_firewall_terminal_action
jutrans_firewall_term_get_action(
    const jutrans_firewall *firewall,
    size_t index);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_FIREWALL_FRAGMENT_IMPLEMENTATION)
#ifndef JUTRANS_FIREWALL_ACTIONS_IMPLEMENTATION_INCLUDED
#define JUTRANS_FIREWALL_ACTIONS_IMPLEMENTATION_INCLUDED

#include <stdio.h>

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
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "then must contain exactly one Terminal Action",
            juconf_path_text(then_path));
        return 0;
    }

    for (index = 0;
         index < JUTRANS_FIREWALL_COUNT(action_names);
         index++) {
        path = jutrans_config_append_path(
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
        if (!jutrans_config_read_bool(tree, path, &boolean, error)) {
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
            jutrans_config_report(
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
            jutrans_config_report(
                error,
                JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
                "discard is not supported in this accept-only profile",
                juconf_path_text(path));
        } else {
            jutrans_config_report(
                error,
                JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
                "reject is not supported in this accept-only profile",
                juconf_path_text(path));
        }
        juconf_path_destroy(path);
        return 0;
    }

    jutrans_config_report(
        error,
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        "Terminal Action is missing",
        juconf_path_text(then_path));
    return 0;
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

#endif
#endif
