#ifndef JUTRANS_FIREWALL_TERMS_H
#define JUTRANS_FIREWALL_TERMS_H

#include <jutrans/firewall.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

JUTRANS_API size_t jutrans_firewall_term_count(
    const jutrans_firewall *firewall);
JUTRANS_API const char *jutrans_firewall_term_name(
    const jutrans_firewall *firewall,
    size_t index);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_FIREWALL_FRAGMENT_IMPLEMENTATION)
#ifndef JUTRANS_FIREWALL_TERMS_IMPLEMENTATION_INCLUDED
#define JUTRANS_FIREWALL_TERMS_IMPLEMENTATION_INCLUDED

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
        jutrans_config_report(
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
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate firewall terms",
            NULL);
        return 0;
    }

    for (index = 0; index < term_count; index++) {
        name = juconf_tree_child_name_at(tree, terms_path, index);
        if (name == NULL) {
            jutrans_config_report(
                error,
                JUTRANS_STATUS_INTERNAL_ERROR,
                "Validated Term identity is unavailable",
                juconf_path_text(terms_path));
            return 0;
        }
        term_path = jutrans_config_append_path(
            terms_path,
            name,
            error);
        if (term_path == NULL) {
            return 0;
        }
        firewall->terms[index].name = jutrans_firewall_copy_string(name);
        if (firewall->terms[index].name == NULL) {
            juconf_path_destroy(term_path);
            jutrans_config_report(
                error,
                JUTRANS_STATUS_INTERNAL_ERROR,
                "Unable to retain Term name",
                NULL);
            return 0;
        }
        firewall->term_count++;

        from_path = jutrans_config_append_path(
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

        then_path = jutrans_config_append_path(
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

#endif
#endif
