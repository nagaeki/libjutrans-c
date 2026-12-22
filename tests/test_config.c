#include <jutrans/config.h>

#include "test_support.h"

#include <string.h>

static const juconf_node_validation_desc config_test_required_validation = {
    .abi_version = JUCONF_ABI_VERSION,
    .required = true
};

static const char *const config_test_mode_values[] = {"tcp", "udp"};
static const juconf_constraint_desc config_test_mode_constraints[] = {
    {
        .abi_version = JUCONF_ABI_VERSION,
        .kind = JUCONF_CONSTRAINT_ENUM_VALUES,
        .value.enum_values = {
            .values = config_test_mode_values,
            .count = sizeof(config_test_mode_values) /
                sizeof(config_test_mode_values[0])
        }
    }
};
static const juconf_node_validation_desc config_test_mode_validation = {
    .abi_version = JUCONF_ABI_VERSION,
    .required = true,
    .constraints = config_test_mode_constraints,
    .constraint_count = sizeof(config_test_mode_constraints) /
        sizeof(config_test_mode_constraints[0])
};

static const juconf_node_desc config_test_service_host_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "host",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING,
    .validation = &config_test_required_validation
};
static const juconf_node_desc config_test_service_port_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "port",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_UINT64,
    .validation = &config_test_required_validation
};
static const juconf_node_desc config_test_service_enabled_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "enabled",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_BOOL,
    .validation = &config_test_required_validation
};
static const juconf_node_desc config_test_service_children[] = {
    config_test_service_host_desc,
    config_test_service_port_desc,
    config_test_service_enabled_desc
};
static const juconf_node_desc config_test_service_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "service",
    .kind = JUCONF_NODE_OBJECT,
    .children = config_test_service_children,
    .child_count = sizeof(config_test_service_children) /
        sizeof(config_test_service_children[0]),
    .validation = &config_test_required_validation
};

static const juconf_node_desc config_test_label_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "label",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING
};
static const juconf_node_desc config_test_labels_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "labels",
    .kind = JUCONF_NODE_MAP,
    .dynamic_child = &config_test_label_desc
};

static const juconf_node_desc config_test_plugin_name_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "name",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_STRING,
    .validation = &config_test_required_validation
};
static const juconf_node_desc config_test_plugin_priority_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "priority",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_INT64,
    .validation = &config_test_required_validation
};
static const juconf_node_desc config_test_plugin_mode_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "mode",
    .kind = JUCONF_NODE_LEAF,
    .leaf_type = JUCONF_LEAF_ENUM,
    .validation = &config_test_mode_validation
};
static const juconf_node_desc config_test_plugin_children[] = {
    config_test_plugin_name_desc,
    config_test_plugin_priority_desc,
    config_test_plugin_mode_desc
};
static const juconf_node_desc config_test_plugin_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "plugin",
    .kind = JUCONF_NODE_OBJECT,
    .children = config_test_plugin_children,
    .child_count = sizeof(config_test_plugin_children) /
        sizeof(config_test_plugin_children[0])
};
static const juconf_constraint_desc config_test_plugins_constraints[] = {
    {
        .abi_version = JUCONF_ABI_VERSION,
        .kind = JUCONF_CONSTRAINT_LIST_MIN_ITEMS,
        .value.count = 1
    }
};
static const juconf_node_validation_desc config_test_plugins_validation = {
    .abi_version = JUCONF_ABI_VERSION,
    .required = true,
    .constraints = config_test_plugins_constraints,
    .constraint_count = sizeof(config_test_plugins_constraints) /
        sizeof(config_test_plugins_constraints[0])
};
static const juconf_node_desc config_test_plugins_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "plugins",
    .kind = JUCONF_NODE_LIST,
    .list_item = &config_test_plugin_desc,
    .identity_leaf = "name",
    .validation = &config_test_plugins_validation
};

static const juconf_node_desc config_test_root_children[] = {
    config_test_service_desc,
    config_test_labels_desc,
    config_test_plugins_desc
};
static const juconf_node_desc config_test_root_desc = {
    .abi_version = JUCONF_ABI_VERSION,
    .name = "root",
    .kind = JUCONF_NODE_OBJECT,
    .children = config_test_root_children,
    .child_count = sizeof(config_test_root_children) /
        sizeof(config_test_root_children[0])
};
static const juconf_schema_desc config_test_schema = {
    .abi_version = JUCONF_ABI_VERSION,
    .identifier = "jutrans.test.configuration",
    .configuration_schema_version = 1,
    .root = &config_test_root_desc
};

static int test_config_parse_rejects_duplicate_json_keys(void)
{
    static const char *duplicate =
        "{\"duplicate\":true,\"duplicate\":false}";
    static const char *escaped_duplicate =
        "{\"duplicate\":true,\"duplic\\u0061te\":false}";
    juconf_tree *tree;
    jutrans_result *error;

    error = NULL;
    tree = jutrans_config_parse(
        &config_test_schema,
        duplicate,
        strlen(duplicate),
        &error);
    CHECK(tree == NULL);
    CHECK(error != NULL);
    CHECK(jutrans_result_get_status(error) == JUTRANS_STATUS_INVALID_JSON);
    jutrans_result_destroy(error);

    error = NULL;
    tree = jutrans_config_parse(
        &config_test_schema,
        escaped_duplicate,
        strlen(escaped_duplicate),
        &error);
    CHECK(tree == NULL);
    CHECK(error != NULL);
    CHECK(jutrans_result_get_status(error) == JUTRANS_STATUS_INVALID_JSON);
    jutrans_result_destroy(error);
    return 1;
}

static int test_config_parse_navigates_typed_tree(void)
{
    static const char *json =
        "{"
        "\"service\":{\"host\":\"edge\",\"port\":8443,\"enabled\":true},"
        "\"labels\":{\"zone\":\"public\",\"tier\":\"edge\"},"
        "\"plugins\":["
        "{\"name\":\"first\",\"priority\":10,\"mode\":\"tcp\"},"
        "{\"name\":\"second\",\"priority\":-2,\"mode\":\"udp\"}"
        "]"
        "}";
    juconf_tree *tree;
    juconf_path *service_path;
    juconf_path *host_path;
    juconf_path *port_path;
    juconf_path *enabled_path;
    juconf_path *labels_path;
    juconf_path *zone_path;
    juconf_path *plugins_path;
    juconf_path *first_path;
    juconf_path *first_priority_path;
    juconf_path *second_path;
    juconf_path *second_mode_path;
    const juconf_value *value;
    jutrans_result *error;
    size_t length;

    error = NULL;
    tree = jutrans_config_parse(
        &config_test_schema,
        json,
        strlen(json),
        &error);
    CHECK(tree != NULL);
    CHECK(error == NULL);

    service_path = juconf_path_create("/service", 8, NULL);
    host_path = juconf_path_create("/service/host", 13, NULL);
    port_path = juconf_path_create("/service/port", 13, NULL);
    enabled_path = juconf_path_create("/service/enabled", 16, NULL);
    labels_path = juconf_path_create("/labels", 7, NULL);
    zone_path = juconf_path_create("/labels/zone", 12, NULL);
    plugins_path = juconf_path_create("/plugins", 8, NULL);
    first_path = juconf_path_create("/plugins/first", 14, NULL);
    first_priority_path =
        juconf_path_create("/plugins/first/priority", 23, NULL);
    second_path = juconf_path_create("/plugins/second", 15, NULL);
    second_mode_path =
        juconf_path_create("/plugins/second/mode", 20, NULL);
    CHECK(service_path != NULL);
    CHECK(host_path != NULL);
    CHECK(port_path != NULL);
    CHECK(enabled_path != NULL);
    CHECK(labels_path != NULL);
    CHECK(zone_path != NULL);
    CHECK(plugins_path != NULL);
    CHECK(first_path != NULL);
    CHECK(first_priority_path != NULL);
    CHECK(second_path != NULL);
    CHECK(second_mode_path != NULL);

    CHECK(juconf_tree_kind_at(tree, service_path, NULL) ==
          JUCONF_NODE_OBJECT);
    value = juconf_tree_get(tree, host_path, NULL);
    CHECK(value != NULL);
    CHECK(strcmp(juconf_value_as_string(value, &length), "edge") == 0);
    CHECK(length == 4);
    value = juconf_tree_get(tree, port_path, NULL);
    CHECK(value != NULL);
    CHECK(juconf_value_as_uint64(value) == 8443);
    value = juconf_tree_get(tree, enabled_path, NULL);
    CHECK(value != NULL);
    CHECK(juconf_value_as_bool(value));

    CHECK(juconf_tree_kind_at(tree, labels_path, NULL) ==
          JUCONF_NODE_MAP);
    CHECK(juconf_tree_child_count(tree, labels_path, NULL) == 2);
    CHECK(strcmp(
              juconf_tree_child_name_at(tree, labels_path, 0),
              "tier") == 0);
    CHECK(strcmp(
              juconf_tree_child_name_at(tree, labels_path, 1),
              "zone") == 0);
    value = juconf_tree_get(tree, zone_path, NULL);
    CHECK(value != NULL);
    CHECK(strcmp(juconf_value_as_string(value, NULL), "public") == 0);

    CHECK(juconf_tree_kind_at(tree, plugins_path, NULL) ==
          JUCONF_NODE_LIST);
    CHECK(strcmp(
              juconf_tree_identity_leaf_at(tree, plugins_path, NULL),
              "name") == 0);
    CHECK(juconf_tree_child_count(tree, plugins_path, NULL) == 2);
    CHECK(strcmp(
              juconf_tree_child_name_at(tree, plugins_path, 0),
              "first") == 0);
    CHECK(strcmp(
              juconf_tree_child_name_at(tree, plugins_path, 1),
              "second") == 0);
    value = juconf_tree_get(tree, first_priority_path, NULL);
    CHECK(value != NULL);
    CHECK(juconf_value_as_int64(value) == 10);
    value = juconf_tree_get(tree, second_mode_path, NULL);
    CHECK(value != NULL);
    CHECK(strcmp(juconf_value_as_string(value, NULL), "udp") == 0);

    juconf_path_destroy(service_path);
    juconf_path_destroy(host_path);
    juconf_path_destroy(port_path);
    juconf_path_destroy(enabled_path);
    juconf_path_destroy(labels_path);
    juconf_path_destroy(zone_path);
    juconf_path_destroy(plugins_path);
    juconf_path_destroy(first_path);
    juconf_path_destroy(first_priority_path);
    juconf_path_destroy(second_path);
    juconf_path_destroy(second_mode_path);
    juconf_tree_destroy(tree);
    return 1;
}

static int test_config_helpers_access_validated_values(void)
{
    static const char *json =
        "{"
        "\"service\":{\"host\":\"edge\",\"port\":8443,\"enabled\":true},"
        "\"plugins\":[{\"name\":\"first\",\"priority\":10,\"mode\":\"tcp\"}]"
        "}";
    juconf_tree *tree;
    juconf_path *root_path;
    juconf_path *service_path;
    juconf_path *host_path;
    juconf_path *enabled_path;
    juconf_path *plugins_path;
    juconf_path *first_path;
    juconf_path *priority_path;
    const char *string_value;
    size_t string_length;
    int64_t integer_value;
    int boolean_value;
    jutrans_result *error;

    error = NULL;
    tree = jutrans_config_parse(
        &config_test_schema,
        json,
        strlen(json),
        &error);
    CHECK(tree != NULL);
    CHECK(error == NULL);

    root_path = juconf_path_create("", 0, NULL);
    CHECK(root_path != NULL);
    service_path = jutrans_config_append_path(root_path, "service", &error);
    CHECK(service_path != NULL);
    CHECK(error == NULL);
    CHECK(strcmp(juconf_path_text(service_path), "/service") == 0);
    host_path = jutrans_config_append_path(service_path, "host", &error);
    CHECK(host_path != NULL);
    CHECK(error == NULL);
    enabled_path = jutrans_config_append_path(
        service_path,
        "enabled",
        &error);
    CHECK(enabled_path != NULL);
    CHECK(error == NULL);
    plugins_path = jutrans_config_append_path(root_path, "plugins", &error);
    CHECK(plugins_path != NULL);
    CHECK(error == NULL);
    first_path = jutrans_config_append_path(plugins_path, "first", &error);
    CHECK(first_path != NULL);
    CHECK(error == NULL);
    priority_path = jutrans_config_append_path(
        first_path,
        "priority",
        &error);
    CHECK(priority_path != NULL);
    CHECK(error == NULL);

    CHECK(jutrans_config_read_string(
        tree,
        host_path,
        &string_value,
        &string_length,
        &error));
    CHECK(error == NULL);
    CHECK(strcmp(string_value, "edge") == 0);
    CHECK(string_length == 4);
    CHECK(jutrans_config_read_bool(
        tree,
        enabled_path,
        &boolean_value,
        &error));
    CHECK(error == NULL);
    CHECK(boolean_value == 1);
    CHECK(jutrans_config_read_int64(
        tree,
        priority_path,
        &integer_value,
        &error));
    CHECK(error == NULL);
    CHECK(integer_value == 10);

    CHECK(!jutrans_config_read_string(
        tree,
        service_path,
        &string_value,
        &string_length,
        &error));
    CHECK(error != NULL);
    CHECK(jutrans_result_get_status(error) == JUTRANS_STATUS_INTERNAL_ERROR);
    CHECK(strcmp(jutrans_result_get_path(error), "/service") == 0);
    jutrans_result_destroy(error);
    error = NULL;

    jutrans_config_report(
        &error,
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        "invalid port",
        "/service/port");
    CHECK(error != NULL);
    CHECK(jutrans_result_get_status(error) ==
          JUTRANS_STATUS_INVALID_CONFIGURATION);
    CHECK(strcmp(jutrans_result_get_message(error), "invalid port") == 0);
    CHECK(strcmp(jutrans_result_get_path(error), "/service/port") == 0);
    jutrans_result_destroy(error);

    juconf_path_destroy(priority_path);
    juconf_path_destroy(first_path);
    juconf_path_destroy(plugins_path);
    juconf_path_destroy(enabled_path);
    juconf_path_destroy(host_path);
    juconf_path_destroy(service_path);
    juconf_path_destroy(root_path);
    juconf_tree_destroy(tree);
    return 1;
}

static int config_error_matches_status(
    jutrans_result *error,
    jutrans_status expected_status)
{
    int matched = error != NULL &&
        jutrans_result_get_status(error) == expected_status &&
        jutrans_result_get_path(error) == NULL;

    jutrans_result_destroy(error);
    return matched;
}

static int test_config_helpers_enforce_error_contract(void)
{
    static const char *json =
        "{"
        "\"service\":{\"host\":\"edge\",\"port\":8443,\"enabled\":true},"
        "\"plugins\":[{\"name\":\"first\",\"priority\":10,\"mode\":\"tcp\"}]"
        "}";
    juconf_tree *tree;
    juconf_path *root_path;
    juconf_path *service_path;
    juconf_path *host_path;
    juconf_path *enabled_path;
    juconf_path *plugins_path;
    juconf_path *first_path;
    juconf_path *priority_path;
    const char *string_value;
    size_t string_length;
    int64_t integer_value;
    int boolean_value;
    jutrans_result *error;
    jutrans_result *stale;

    error = NULL;
    tree = jutrans_config_parse(
        &config_test_schema,
        json,
        strlen(json),
        &error);
    CHECK(tree != NULL);
    CHECK(error == NULL);
    root_path = juconf_path_create("", 0, NULL);
    CHECK(root_path != NULL);

    stale = jutrans_result_create(
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        "stale error");
    CHECK(stale != NULL);
    error = stale;
    service_path = jutrans_config_append_path(
        root_path,
        "service",
        &error);
    CHECK(service_path != NULL);
    CHECK(error == NULL);
    jutrans_result_destroy(stale);

    host_path = jutrans_config_append_path(service_path, "host", &error);
    CHECK(host_path != NULL);
    CHECK(error == NULL);
    enabled_path = jutrans_config_append_path(
        service_path,
        "enabled",
        &error);
    CHECK(enabled_path != NULL);
    CHECK(error == NULL);
    plugins_path = jutrans_config_append_path(
        root_path,
        "plugins",
        &error);
    CHECK(plugins_path != NULL);
    CHECK(error == NULL);
    first_path = jutrans_config_append_path(
        plugins_path,
        "first",
        &error);
    CHECK(first_path != NULL);
    CHECK(error == NULL);
    priority_path = jutrans_config_append_path(
        first_path,
        "priority",
        &error);
    CHECK(priority_path != NULL);
    CHECK(error == NULL);

    stale = jutrans_result_create(
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        "stale error");
    CHECK(stale != NULL);
    error = stale;
    CHECK(jutrans_config_read_string(
        tree,
        host_path,
        &string_value,
        &string_length,
        &error));
    CHECK(error == NULL);
    CHECK(strcmp(string_value, "edge") == 0);
    CHECK(string_length == 4);
    jutrans_result_destroy(stale);

    stale = jutrans_result_create(
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        "stale error");
    CHECK(stale != NULL);
    error = stale;
    CHECK(jutrans_config_read_bool(
        tree,
        enabled_path,
        &boolean_value,
        &error));
    CHECK(error == NULL);
    CHECK(boolean_value == 1);
    jutrans_result_destroy(stale);

    stale = jutrans_result_create(
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        "stale error");
    CHECK(stale != NULL);
    error = stale;
    CHECK(jutrans_config_read_int64(
        tree,
        priority_path,
        &integer_value,
        &error));
    CHECK(error == NULL);
    CHECK(integer_value == 10);
    jutrans_result_destroy(stale);

    error = NULL;
    CHECK(jutrans_config_append_path(NULL, "service", &error) == NULL);
    CHECK(config_error_matches_status(
        error,
        JUTRANS_STATUS_INVALID_ARGUMENT));

    error = NULL;
    CHECK(jutrans_config_append_path(root_path, NULL, &error) == NULL);
    CHECK(config_error_matches_status(
        error,
        JUTRANS_STATUS_INVALID_ARGUMENT));

    error = NULL;
    CHECK(!jutrans_config_read_string(
        NULL,
        host_path,
        &string_value,
        &string_length,
        &error));
    CHECK(config_error_matches_status(
        error,
        JUTRANS_STATUS_INVALID_ARGUMENT));

    error = NULL;
    CHECK(!jutrans_config_read_bool(
        tree,
        NULL,
        &boolean_value,
        &error));
    CHECK(config_error_matches_status(
        error,
        JUTRANS_STATUS_INVALID_ARGUMENT));

    error = NULL;
    CHECK(!jutrans_config_read_string(
        tree,
        host_path,
        NULL,
        &string_length,
        &error));
    CHECK(config_error_matches_status(
        error,
        JUTRANS_STATUS_INVALID_ARGUMENT));

    error = NULL;
    CHECK(!jutrans_config_read_string(
        tree,
        host_path,
        &string_value,
        NULL,
        &error));
    CHECK(config_error_matches_status(
        error,
        JUTRANS_STATUS_INVALID_ARGUMENT));

    error = NULL;
    CHECK(!jutrans_config_read_bool(
        tree,
        enabled_path,
        NULL,
        &error));
    CHECK(config_error_matches_status(
        error,
        JUTRANS_STATUS_INVALID_ARGUMENT));

    error = NULL;
    CHECK(!jutrans_config_read_int64(
        tree,
        priority_path,
        NULL,
        &error));
    CHECK(config_error_matches_status(
        error,
        JUTRANS_STATUS_INVALID_ARGUMENT));

    juconf_path_destroy(priority_path);
    juconf_path_destroy(first_path);
    juconf_path_destroy(plugins_path);
    juconf_path_destroy(enabled_path);
    juconf_path_destroy(host_path);
    juconf_path_destroy(service_path);
    juconf_path_destroy(root_path);
    juconf_tree_destroy(tree);
    return 1;
}

static int test_config_parse_maps_invalid_inputs_and_paths(void)
{
    static const char invalid_utf8[] =
        "{\"service\":{\"host\":\"\xFF\","
        "\"port\":1,\"enabled\":true},"
        "\"plugins\":[{\"name\":\"one\",\"priority\":1,\"mode\":\"tcp\"}]}";
    static const char *cases[] = {
        "{",
        "{\"service\":{}} trailing",
        invalid_utf8,
        "{\"service\":{\"host\":\"edge\",\"port\":1,\"enabled\":true,"
        "\"host\":\"other\"},"
        "\"plugins\":[{\"name\":\"one\",\"priority\":1,\"mode\":\"tcp\"}]}",
        "{\"service\":{\"host\":\"edge\",\"port\":1,\"enabled\":true,"
        "\"extra\":false},"
        "\"plugins\":[{\"name\":\"one\",\"priority\":1,\"mode\":\"tcp\"}]}",
        "{\"service\":{\"host\":\"edge\",\"enabled\":true},"
        "\"plugins\":[{\"name\":\"one\",\"priority\":1,\"mode\":\"tcp\"}]}",
        "{\"service\":[],"
        "\"plugins\":[{\"name\":\"one\",\"priority\":1,\"mode\":\"tcp\"}]}",
        "{\"service\":{\"host\":\"edge\",\"port\":\"1\",\"enabled\":true},"
        "\"plugins\":[{\"name\":\"one\",\"priority\":1,\"mode\":\"tcp\"}]}",
        "{\"service\":{\"host\":\"edge\",\"port\":1,\"enabled\":true},"
        "\"plugins\":["
        "{\"name\":\"one\",\"priority\":1,\"mode\":\"tcp\"},"
        "{\"name\":\"one\",\"priority\":2,\"mode\":\"udp\"}]}"
    };
    static const jutrans_status expected_status[] = {
        JUTRANS_STATUS_INVALID_JSON,
        JUTRANS_STATUS_INVALID_JSON,
        JUTRANS_STATUS_INVALID_JSON,
        JUTRANS_STATUS_INVALID_JSON,
        JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        JUTRANS_STATUS_INVALID_CONFIGURATION,
        JUTRANS_STATUS_INVALID_CONFIGURATION
    };
    static const char *expected_path[] = {
        NULL,
        NULL,
        NULL,
        NULL,
        "/service/extra",
        "/service/port",
        "/service",
        "/service/port",
        "/plugins/one"
    };
    size_t index;

    for (index = 0; index < sizeof(cases) / sizeof(cases[0]); index++) {
        juconf_tree *tree;
        jutrans_result *error;
        const char *path;

        error = NULL;
        tree = jutrans_config_parse(
            &config_test_schema,
            cases[index],
            strlen(cases[index]),
            &error);
        if (tree != NULL) {
            fprintf(
                stderr,
                "case %zu parsed unexpectedly\n",
                index);
            juconf_tree_destroy(tree);
        }
        CHECK(tree == NULL);
        CHECK(error != NULL);
        CHECK(jutrans_result_get_status(error) == expected_status[index]);
        path = jutrans_result_get_path(error);
        if (expected_path[index] == NULL) {
            CHECK(path == NULL);
        } else {
            CHECK(path != NULL);
            CHECK(strcmp(path, expected_path[index]) == 0);
        }
        jutrans_result_destroy(error);
    }
    return 1;
}

static int test_shared_juconf_results_map_to_jutrans(void)
{
    static const char unknown_field[] = "{\"unknown\":true}";
    juconf_result *source;
    juconf_tree *tree;
    jutrans_result *mapped;

    source = NULL;
    tree = juconf_tree_from_json(
        &config_test_schema,
        "{",
        1,
        &source);
    CHECK(tree == NULL);
    CHECK(source != NULL);
    CHECK(juconf_result_status(source) == JUCONF_STATUS_INVALID_JSON);
    mapped = jutrans_result_from_juconf(source);
    CHECK(mapped != NULL);
    CHECK(jutrans_result_get_status(mapped) == JUTRANS_STATUS_INVALID_JSON);
    CHECK(strcmp(
              jutrans_result_get_message(mapped),
              juconf_result_message(source)) == 0);
    CHECK(jutrans_result_get_path(mapped) == NULL);
    juconf_result_destroy(source);
    jutrans_result_destroy(mapped);

    source = NULL;
    tree = juconf_tree_from_json(
        &config_test_schema,
        unknown_field,
        strlen(unknown_field),
        &source);
    CHECK(tree == NULL);
    CHECK(source != NULL);
    CHECK(juconf_result_status(source) == JUCONF_STATUS_UNKNOWN_FIELD);
    mapped = jutrans_result_from_juconf(source);
    CHECK(mapped != NULL);
    CHECK(jutrans_result_get_status(mapped) ==
          JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION);
    CHECK(jutrans_result_get_path(mapped) != NULL);
    CHECK(strcmp(
              jutrans_result_get_path(mapped),
              juconf_result_path(source)) == 0);
    CHECK(strcmp(jutrans_result_get_path(mapped), "/unknown") == 0);
    juconf_result_destroy(source);
    jutrans_result_destroy(mapped);

    mapped = jutrans_result_from_juconf(NULL);
    CHECK(mapped != NULL);
    CHECK(jutrans_result_get_status(mapped) ==
          JUTRANS_STATUS_INVALID_ARGUMENT);
    jutrans_result_destroy(mapped);
    return 1;
}

int main(void)
{
    int passed = 1;

    passed = test_config_parse_rejects_duplicate_json_keys() && passed;
    passed = test_config_parse_navigates_typed_tree() && passed;
    passed = test_config_helpers_access_validated_values() && passed;
    passed = test_config_helpers_enforce_error_contract() && passed;
    passed = test_config_parse_maps_invalid_inputs_and_paths() && passed;
    passed = test_shared_juconf_results_map_to_jutrans() && passed;

    return passed ? 0 : 1;
}
