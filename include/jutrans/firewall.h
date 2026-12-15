#ifndef JUTRANS_FIREWALL_H
#define JUTRANS_FIREWALL_H

#include <jutrans/config.h>
#include <jutrans/result.h>

#include <stddef.h>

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

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int jutrans_firewall_string_has_no_nul(
    const char *value,
    size_t length)
{
    return value != NULL && strlen(value) == length;
}

static int jutrans_firewall_allowed_key(
    const char *key,
    const char *const *allowed,
    size_t allowed_count)
{
    size_t index;

    for (index = 0; index < allowed_count; index++) {
        if (strcmp(key, allowed[index]) == 0) {
            return 1;
        }
    }
    return 0;
}

static int jutrans_firewall_check_keys(
    const jutrans_config_node *object,
    const char *const *allowed,
    size_t allowed_count,
    const char *path,
    jutrans_result **error)
{
    size_t index;
    const char *key;
    const jutrans_config_node *value;
    char full_path[256];

    index = 0;
    while (jutrans_config_object_get_at(object, index, &key, &value)) {
        if (!jutrans_firewall_allowed_key(key, allowed, allowed_count)) {
            if (snprintf(full_path, sizeof(full_path), "%s.%s", path, key) >=
                (int)sizeof(full_path)) {
                full_path[sizeof(full_path) - 1] = '\0';
            }
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
                "Configuration contains an unknown field",
                full_path);
            return 0;
        }
        index++;
    }
    return 1;
}

static const jutrans_config_node *jutrans_firewall_get_object(
    const jutrans_config_node *parent,
    const char *key,
    const char *path,
    jutrans_result **error)
{
    const jutrans_config_node *node;

    node = jutrans_config_object_get(parent, key);
    if (node == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Required configuration object is missing",
            path);
        return NULL;
    }
    if (jutrans_config_node_get_kind(node) !=
        JUTRANS_CONFIG_NODE_OBJECT) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Configuration value must be an object",
            path);
        return NULL;
    }
    return node;
}

static const jutrans_config_node *jutrans_firewall_get_array(
    const jutrans_config_node *parent,
    const char *key,
    const char *path,
    jutrans_result **error)
{
    const jutrans_config_node *node;

    node = jutrans_config_object_get(parent, key);
    if (node == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Required configuration array is missing",
            path);
        return NULL;
    }
    if (jutrans_config_node_get_kind(node) !=
        JUTRANS_CONFIG_NODE_ARRAY) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Configuration value must be an array",
            path);
        return NULL;
    }
    return node;
}

static int jutrans_firewall_get_string(
    const jutrans_config_node *parent,
    const char *key,
    const char *path,
    const char **value,
    size_t *length,
    jutrans_result **error)
{
    const jutrans_config_node *node;

    *value = NULL;
    *length = 0;
    node = jutrans_config_object_get(parent, key);
    if (node == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Required string is missing",
            path);
        return 0;
    }
    if (!jutrans_config_node_get_string(node, value, length) ||
        !jutrans_firewall_string_has_no_nul(*value, *length)) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Configuration value must be a string without NUL bytes",
            path);
        return 0;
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

static int jutrans_firewall_parse_match(
    const jutrans_config_node *from,
    const char *path,
    jutrans_firewall_match *match,
    jutrans_result **error)
{
    static const char *const allowed[] = {
        "source-address",
        "destination-address",
        "protocol",
        "source-port",
        "destination-port"
    };
    const jutrans_config_node *node;
    const char *value;
    char full_path[256];
    size_t length;
    long long port;

    memset(match, 0, sizeof(*match));
    if (!jutrans_firewall_check_keys(
            from,
            allowed,
            sizeof(allowed) / sizeof(allowed[0]),
            path,
            error)) {
        return 0;
    }
    if (jutrans_config_object_size(from) == 0) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "from must contain at least one Match Condition",
            path);
        return 0;
    }

    node = jutrans_config_object_get(from, "source-address");
    if (node != NULL) {
        snprintf(full_path, sizeof(full_path), "%s.source-address", path);
        if (!jutrans_config_node_get_string(node, &value, &length) ||
            !jutrans_firewall_string_has_no_nul(value, length) ||
            !jutrans_firewall_parse_ipv4_cidr(
                value,
                length,
                match->source_address)) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "source-address must be an IPv4 address or prefix",
                full_path);
            return 0;
        }
    }

    node = jutrans_config_object_get(from, "destination-address");
    if (node != NULL) {
        snprintf(full_path, sizeof(full_path), "%s.destination-address", path);
        if (!jutrans_config_node_get_string(node, &value, &length) ||
            !jutrans_firewall_string_has_no_nul(value, length) ||
            !jutrans_firewall_parse_ipv4_cidr(
                value,
                length,
                match->destination_address)) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "destination-address must be an IPv4 address or prefix",
                full_path);
            return 0;
        }
    }

    node = jutrans_config_object_get(from, "protocol");
    if (node != NULL) {
        snprintf(full_path, sizeof(full_path), "%s.protocol", path);
        if (!jutrans_config_node_get_string(node, &value, &length) ||
            !jutrans_firewall_string_has_no_nul(value, length)) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "protocol must be a string",
                full_path);
            return 0;
        }
        if (strcmp(value, "tcp") == 0) {
            match->protocol = 1;
        } else if (strcmp(value, "udp") == 0) {
            match->protocol = 2;
        } else {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
                "protocol is not supported",
                full_path);
            return 0;
        }
    }

    node = jutrans_config_object_get(from, "source-port");
    if (node != NULL) {
        snprintf(full_path, sizeof(full_path), "%s.source-port", path);
        if (!jutrans_config_node_get_integer(node, &port) ||
            port < 1 || port > 65535) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "source-port must be an integer from 1 through 65535",
                full_path);
            return 0;
        }
        match->source_port = (int)port;
        match->has_source_port = 1;
    }

    node = jutrans_config_object_get(from, "destination-port");
    if (node != NULL) {
        snprintf(full_path, sizeof(full_path), "%s.destination-port", path);
        if (!jutrans_config_node_get_integer(node, &port) ||
            port < 1 || port > 65535) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "destination-port must be an integer from 1 through 65535",
                full_path);
            return 0;
        }
        match->destination_port = (int)port;
        match->has_destination_port = 1;
    }

    if (match->has_source_port && match->protocol == 0) {
        snprintf(full_path, sizeof(full_path), "%s.source-port", path);
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "source-port requires protocol",
            full_path);
        return 0;
    }
    if (match->has_destination_port && match->protocol == 0) {
        snprintf(full_path, sizeof(full_path), "%s.destination-port", path);
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "destination-port requires protocol",
            full_path);
        return 0;
    }

    return 1;
}

static int jutrans_firewall_parse_action(
    const jutrans_config_node *then_node,
    const char *path,
    jutrans_firewall_terminal_action *action,
    jutrans_result **error)
{
    static const char *const known[] = {
        "accept",
        "discard",
        "reject"
    };
    const jutrans_config_node *node;
    const char *key;
    const jutrans_config_node *value;
    char full_path[256];
    int boolean;
    size_t index;

    index = 0;
    while (jutrans_config_object_get_at(then_node, index, &key, &value)) {
        if (!jutrans_firewall_allowed_key(
                key,
                known,
                sizeof(known) / sizeof(known[0]))) {
            snprintf(full_path, sizeof(full_path), "%s.%s", path, key);
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
                "Unknown Terminal Action",
                full_path);
            return 0;
        }
        index++;
    }

    if (jutrans_config_object_size(then_node) != 1) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "then must contain exactly one Terminal Action",
            path);
        return 0;
    }

    node = jutrans_config_object_get(then_node, "accept");
    if (node != NULL) {
        snprintf(full_path, sizeof(full_path), "%s.accept", path);
        if (!jutrans_config_node_get_boolean(node, &boolean) || !boolean) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "accept must be true",
                full_path);
            return 0;
        }
        *action = JUTRANS_FIREWALL_TERMINAL_ACTION_ACCEPT;
        return 1;
    }

    node = jutrans_config_object_get(then_node, "discard");
    if (node != NULL) {
        snprintf(full_path, sizeof(full_path), "%s.discard", path);
        if (!jutrans_config_node_get_boolean(node, &boolean) || !boolean) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "discard must be true",
                full_path);
            return 0;
        }
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "discard is not supported in this accept-only profile",
            full_path);
        return 0;
    }

    node = jutrans_config_object_get(then_node, "reject");
    if (node != NULL) {
        snprintf(full_path, sizeof(full_path), "%s.reject", path);
        if (!jutrans_config_node_get_boolean(node, &boolean) || !boolean) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "reject must be true",
                full_path);
            return 0;
        }
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "reject is not supported in this accept-only profile",
            full_path);
        return 0;
    }

    jutrans_firewall_report(
        error,
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        "Terminal Action is missing",
        path);
    return 0;
}

static int jutrans_firewall_parse_terms(
    const jutrans_config_node *terms_node,
    jutrans_firewall *firewall,
    jutrans_result **error)
{
    static const char *const allowed_term_keys[] = {
        "name",
        "from",
        "then"
    };
    size_t term_count;
    size_t index;
    size_t previous;
    const jutrans_config_node *term_node;
    const jutrans_config_node *from_node;
    const jutrans_config_node *then_node;
    const char *name;
    size_t name_length;
    char path[256];
    char child_path[256];

    term_count = jutrans_config_array_size(terms_node);
    if (term_count == 0) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Filter must contain at least one Term",
            "configuration.firewall.family.inet.filter[0].term");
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
        snprintf(
            path,
            sizeof(path),
            "configuration.firewall.family.inet.filter[0].term[%zu]",
            index);
        term_node = jutrans_config_array_get(terms_node, index);
        if (term_node == NULL ||
            jutrans_config_node_get_kind(term_node) !=
                JUTRANS_CONFIG_NODE_OBJECT) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "Term must be an object",
                path);
            return 0;
        }
        if (!jutrans_firewall_check_keys(
                term_node,
                allowed_term_keys,
                sizeof(allowed_term_keys) / sizeof(allowed_term_keys[0]),
                path,
                error)) {
            return 0;
        }

        snprintf(child_path, sizeof(child_path), "%s.name", path);
        if (!jutrans_firewall_get_string(
                term_node,
                "name",
                child_path,
                &name,
                &name_length,
                error)) {
            return 0;
        }
        if (name_length == 0) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "Term name must not be empty",
                child_path);
            return 0;
        }
        for (previous = 0; previous < index; previous++) {
            if (strcmp(name, firewall->terms[previous].name) == 0) {
                jutrans_firewall_report(
                    error,
                    JUTRANS_STATUS_INVALID_CONFIGURATION,
                    "Term names must be unique within a Filter",
                    child_path);
                return 0;
            }
        }
        firewall->terms[index].name = jutrans_firewall_copy_string(name);
        if (firewall->terms[index].name == NULL) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INTERNAL_ERROR,
                "Unable to retain Term name",
                NULL);
            return 0;
        }
        firewall->term_count++;

        from_node = jutrans_config_object_get(term_node, "from");
        if (from_node != NULL) {
            snprintf(child_path, sizeof(child_path), "%s.from", path);
            if (jutrans_config_node_get_kind(from_node) !=
                JUTRANS_CONFIG_NODE_OBJECT) {
                jutrans_firewall_report(
                    error,
                    JUTRANS_STATUS_INVALID_CONFIGURATION,
                    "from must be an object",
                    child_path);
                return 0;
            }
            if (!jutrans_firewall_parse_match(
                    from_node,
                    child_path,
                    &firewall->terms[index].match,
                    error)) {
                return 0;
            }
        }

        snprintf(child_path, sizeof(child_path), "%s.then", path);
        then_node = jutrans_config_object_get(term_node, "then");
        if (then_node == NULL) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "Term is missing then",
                child_path);
            return 0;
        }
        if (jutrans_config_node_get_kind(then_node) !=
            JUTRANS_CONFIG_NODE_OBJECT) {
            jutrans_firewall_report(
                error,
                JUTRANS_STATUS_INVALID_CONFIGURATION,
                "then must be an object",
                child_path);
            return 0;
        }
        if (!jutrans_firewall_parse_action(
                then_node,
                child_path,
                &firewall->terms[index].action,
                error)) {
            return 0;
        }
    }

    return 1;
}

static int jutrans_firewall_parse_attachment(
    const jutrans_config_node *interfaces_node,
    const char *filter_name,
    char **interface_name,
    jutrans_result **error)
{
    static const char *const root_keys[] = {
        "interface"
    };
    static const char *const interface_keys[] = {
        "name",
        "unit"
    };
    static const char *const unit_keys[] = {
        "name",
        "family"
    };
    static const char *const family_keys[] = {
        "inet"
    };
    static const char *const inet_keys[] = {
        "filter"
    };
    static const char *const filter_keys[] = {
        "input"
    };
    const jutrans_config_node *interfaces;
    const jutrans_config_node *interface_node;
    const jutrans_config_node *unit_node;
    const jutrans_config_node *family_node;
    const jutrans_config_node *inet_node;
    const jutrans_config_node *filter_node;
    const char *name;
    const char *unit_name;
    const char *input_name;
    size_t length;
    size_t unit_length;
    size_t input_length;

    if (!jutrans_firewall_check_keys(
            interfaces_node,
            root_keys,
            sizeof(root_keys) / sizeof(root_keys[0]),
            "configuration.interfaces",
            error)) {
        return 0;
    }

    interfaces = jutrans_firewall_get_array(
        interfaces_node,
        "interface",
        "configuration.interfaces.interface",
        error);
    if (interfaces == NULL) {
        return 0;
    }
    if (jutrans_config_array_size(interfaces) != 1) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "interfaces.interface must contain exactly one interface",
            "configuration.interfaces.interface");
        return 0;
    }

    interface_node = jutrans_config_array_get(interfaces, 0);
    if (interface_node == NULL ||
        jutrans_config_node_get_kind(interface_node) !=
            JUTRANS_CONFIG_NODE_OBJECT) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "interface must be an object",
            "configuration.interfaces.interface[0]");
        return 0;
    }
    if (!jutrans_firewall_check_keys(
            interface_node,
            interface_keys,
            sizeof(interface_keys) / sizeof(interface_keys[0]),
            "configuration.interfaces.interface[0]",
            error)) {
        return 0;
    }
    if (!jutrans_firewall_get_string(
            interface_node,
            "name",
            "configuration.interfaces.interface[0].name",
            &name,
            &length,
            error)) {
        return 0;
    }
    if (!jutrans_firewall_valid_name(name, length, 15)) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Interface name is invalid",
            "configuration.interfaces.interface[0].name");
        return 0;
    }
    *interface_name = jutrans_firewall_copy_string(name);
    if (*interface_name == NULL) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to retain interface name",
            NULL);
        return 0;
    }

    unit_node = jutrans_firewall_get_array(
        interface_node,
        "unit",
        "configuration.interfaces.interface[0].unit",
        error);
    if (unit_node == NULL) {
        return 0;
    }
    if (jutrans_config_array_size(unit_node) != 1) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "unit must contain exactly one unit",
            "configuration.interfaces.interface[0].unit");
        return 0;
    }

    unit_node = jutrans_config_array_get(unit_node, 0);
    if (unit_node == NULL ||
        jutrans_config_node_get_kind(unit_node) !=
            JUTRANS_CONFIG_NODE_OBJECT) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "unit must be an object",
            "configuration.interfaces.interface[0].unit[0]");
        return 0;
    }
    if (!jutrans_firewall_check_keys(
            unit_node,
            unit_keys,
            sizeof(unit_keys) / sizeof(unit_keys[0]),
            "configuration.interfaces.interface[0].unit[0]",
            error)) {
        return 0;
    }
    if (!jutrans_firewall_get_string(
            unit_node,
            "name",
            "configuration.interfaces.interface[0].unit[0].name",
            &unit_name,
            &unit_length,
            error)) {
        return 0;
    }
    if (unit_length != 1 || strcmp(unit_name, "0") != 0) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "Only unit name 0 is supported",
            "configuration.interfaces.interface[0].unit[0].name");
        return 0;
    }

    family_node = jutrans_firewall_get_object(
        unit_node,
        "family",
        "configuration.interfaces.interface[0].unit[0].family",
        error);
    if (family_node == NULL) {
        return 0;
    }
    if (!jutrans_firewall_check_keys(
            family_node,
            family_keys,
            sizeof(family_keys) / sizeof(family_keys[0]),
            "configuration.interfaces.interface[0].unit[0].family",
            error)) {
        return 0;
    }
    inet_node = jutrans_firewall_get_object(
        family_node,
        "inet",
        "configuration.interfaces.interface[0].unit[0].family.inet",
        error);
    if (inet_node == NULL) {
        return 0;
    }
    if (!jutrans_firewall_check_keys(
            inet_node,
            inet_keys,
            sizeof(inet_keys) / sizeof(inet_keys[0]),
            "configuration.interfaces.interface[0].unit[0].family.inet",
            error)) {
        return 0;
    }
    filter_node = jutrans_firewall_get_object(
        inet_node,
        "filter",
        "configuration.interfaces.interface[0].unit[0].family.inet.filter",
        error);
    if (filter_node == NULL) {
        return 0;
    }
    if (!jutrans_firewall_check_keys(
            filter_node,
            filter_keys,
            sizeof(filter_keys) / sizeof(filter_keys[0]),
            "configuration.interfaces.interface[0].unit[0].family.inet.filter",
            error)) {
        return 0;
    }
    if (!jutrans_firewall_get_string(
            filter_node,
            "input",
            "configuration.interfaces.interface[0].unit[0].family.inet.filter.input",
            &input_name,
            &input_length,
            error)) {
        return 0;
    }
    if (strcmp(input_name, filter_name) != 0) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Ingress Filter Attachment references an unknown Filter",
            "configuration.interfaces.interface[0].unit[0].family.inet.filter.input");
        return 0;
    }

    return 1;
}

JUTRANS_API jutrans_firewall *jutrans_firewall_parse(
    const char *configuration_json,
    size_t length,
    jutrans_result **error)
{
    static const char *const root_keys[] = {
        "firewall",
        "interfaces"
    };
    static const char *const firewall_keys[] = {
        "family"
    };
    static const char *const family_keys[] = {
        "inet"
    };
    static const char *const inet_keys[] = {
        "filter"
    };
    static const char *const filter_keys[] = {
        "name",
        "term"
    };
    jutrans_config_tree *tree;
    const jutrans_config_node *root;
    const jutrans_config_node *firewall_node;
    const jutrans_config_node *interfaces_node;
    const jutrans_config_node *family_node;
    const jutrans_config_node *inet_node;
    const jutrans_config_node *filters_node;
    const jutrans_config_node *filter_node;
    const jutrans_config_node *terms_node;
    const char *filter_name;
    size_t filter_name_length;
    jutrans_firewall *firewall;
    int success;

    if (error != NULL) {
        *error = NULL;
    }
    tree = jutrans_config_parse(configuration_json, length, error);
    if (tree == NULL) {
        return NULL;
    }

    firewall = (jutrans_firewall *)calloc(1, sizeof(*firewall));
    if (firewall == NULL) {
        jutrans_config_tree_destroy(tree);
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate firewall model",
            NULL);
        return NULL;
    }

    success = 0;
    root = jutrans_config_root(tree);
    if (root == NULL ||
        jutrans_config_node_get_kind(root) != JUTRANS_CONFIG_NODE_OBJECT) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "configuration must be an object",
            "configuration");
        goto cleanup;
    }
    if (!jutrans_firewall_check_keys(
            root,
            root_keys,
            sizeof(root_keys) / sizeof(root_keys[0]),
            "configuration",
            error)) {
        goto cleanup;
    }
    interfaces_node = jutrans_firewall_get_object(
        root,
        "interfaces",
        "configuration.interfaces",
        error);
    if (interfaces_node == NULL) {
        goto cleanup;
    }

    firewall_node = jutrans_firewall_get_object(
        root,
        "firewall",
        "configuration.firewall",
        error);
    if (firewall_node == NULL) {
        goto cleanup;
    }
    if (!jutrans_firewall_check_keys(
            firewall_node,
            firewall_keys,
            sizeof(firewall_keys) / sizeof(firewall_keys[0]),
            "configuration.firewall",
            error)) {
        goto cleanup;
    }
    family_node = jutrans_firewall_get_object(
        firewall_node,
        "family",
        "configuration.firewall.family",
        error);
    if (family_node == NULL) {
        goto cleanup;
    }
    if (!jutrans_firewall_check_keys(
            family_node,
            family_keys,
            sizeof(family_keys) / sizeof(family_keys[0]),
            "configuration.firewall.family",
            error)) {
        goto cleanup;
    }
    inet_node = jutrans_firewall_get_object(
        family_node,
        "inet",
        "configuration.firewall.family.inet",
        error);
    if (inet_node == NULL) {
        goto cleanup;
    }
    if (!jutrans_firewall_check_keys(
            inet_node,
            inet_keys,
            sizeof(inet_keys) / sizeof(inet_keys[0]),
            "configuration.firewall.family.inet",
            error)) {
        goto cleanup;
    }

    filters_node = jutrans_firewall_get_array(
        inet_node,
        "filter",
        "configuration.firewall.family.inet.filter",
        error);
    if (filters_node == NULL) {
        goto cleanup;
    }
    if (jutrans_config_array_size(filters_node) != 1) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "filter must contain exactly one Filter",
            "configuration.firewall.family.inet.filter");
        goto cleanup;
    }

    filter_node = jutrans_config_array_get(filters_node, 0);
    if (filter_node == NULL ||
        jutrans_config_node_get_kind(filter_node) !=
            JUTRANS_CONFIG_NODE_OBJECT) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Filter must be an object",
            "configuration.firewall.family.inet.filter[0]");
        goto cleanup;
    }
    if (!jutrans_firewall_check_keys(
            filter_node,
            filter_keys,
            sizeof(filter_keys) / sizeof(filter_keys[0]),
            "configuration.firewall.family.inet.filter[0]",
            error)) {
        goto cleanup;
    }
    if (!jutrans_firewall_get_string(
            filter_node,
            "name",
            "configuration.firewall.family.inet.filter[0].name",
            &filter_name,
            &filter_name_length,
            error)) {
        goto cleanup;
    }
    if (!jutrans_firewall_valid_name(filter_name, filter_name_length, 20)) {
        jutrans_firewall_report(
            error,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "Filter name is invalid",
            "configuration.firewall.family.inet.filter[0].name");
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

    terms_node = jutrans_firewall_get_array(
        filter_node,
        "term",
        "configuration.firewall.family.inet.filter[0].term",
        error);
    if (terms_node == NULL) {
        goto cleanup;
    }
    if (!jutrans_firewall_parse_terms(terms_node, firewall, error)) {
        goto cleanup;
    }
    if (!jutrans_firewall_parse_attachment(
            interfaces_node,
            firewall->filter_name,
            &firewall->interface_name,
            error)) {
        goto cleanup;
    }

    success = 1;

cleanup:
    jutrans_config_tree_destroy(tree);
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

    if (conditions == NULL) {
        return 0;
    }
    memset(conditions, 0, sizeof(*conditions));
    if (firewall == NULL || index >= firewall->term_count) {
        return 0;
    }

    match = &firewall->terms[index].match;
    if (match->source_address[0] != '\0') {
        conditions->source_address = match->source_address;
    }
    if (match->destination_address[0] != '\0') {
        conditions->destination_address = match->destination_address;
    }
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
