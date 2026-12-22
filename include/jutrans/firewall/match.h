#ifndef JUTRANS_FIREWALL_MATCH_H
#define JUTRANS_FIREWALL_MATCH_H

#include <jutrans/firewall.h>

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jutrans_firewall_match_conditions {
    uint32_t abi_version;
    size_t struct_size;
    const char *source_address;
    const char *destination_address;
    const char *protocol;
    int source_port;
    int destination_port;
} jutrans_firewall_match_conditions;

/*
 * The caller initializes abi_version to JUTRANS_ABI_VERSION and struct_size to
 * sizeof(*conditions) before passing the descriptor.
 */
JUTRANS_API int jutrans_firewall_term_get_matches(
    const jutrans_firewall *firewall,
    size_t index,
    jutrans_firewall_match_conditions *conditions);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_FIREWALL_FRAGMENT_IMPLEMENTATION)
#ifndef JUTRANS_FIREWALL_MATCH_IMPLEMENTATION_INCLUDED
#define JUTRANS_FIREWALL_MATCH_IMPLEMENTATION_INCLUDED

#include <arpa/inet.h>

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

    path = jutrans_config_append_path(from_path, key, error);
    if (path == NULL) {
        return 0;
    }
    success = 1;
    if (juconf_tree_contains(tree, path)) {
        if (!jutrans_config_read_string(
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
            jutrans_config_report(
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

    path = jutrans_config_append_path(from_path, key, error);
    if (path == NULL) {
        return 0;
    }
    *present = juconf_tree_contains(tree, path) ? 1 : 0;
    success = 1;
    if (*present) {
        if (!jutrans_config_read_int64(tree, path, &value, error)) {
            success = 0;
        } else if (value < 1 || value > 65535) {
            jutrans_config_report(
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
        jutrans_config_report(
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

    protocol_path = jutrans_config_append_path(
        from_path,
        "protocol",
        error);
    if (protocol_path == NULL) {
        return 0;
    }
    success = 1;
    if (juconf_tree_contains(tree, protocol_path)) {
        if (!jutrans_config_read_string(
                tree,
                protocol_path,
                &protocol,
                &protocol_length,
                error)) {
            success = 0;
        } else if (strlen(protocol) != protocol_length) {
            jutrans_config_report(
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
            jutrans_config_report(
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
        port_path = jutrans_config_append_path(
            from_path,
            "source-port",
            error);
        if (port_path == NULL) {
            return 0;
        }
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "source-port requires protocol",
            juconf_path_text(port_path));
        juconf_path_destroy(port_path);
        return 0;
    }
    if (match->has_destination_port && match->protocol == 0) {
        port_path = jutrans_config_append_path(
            from_path,
            "destination-port",
            error);
        if (port_path == NULL) {
            return 0;
        }
        jutrans_config_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "destination-port requires protocol",
            juconf_path_text(port_path));
        juconf_path_destroy(port_path);
        return 0;
    }
    return 1;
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

#endif
#endif
