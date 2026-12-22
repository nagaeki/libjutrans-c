#include <jutrans/jutrans.h>

#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__,         \
                    __LINE__, #condition);                                   \
            return 0;                                                        \
        }                                                                    \
    } while (0)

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

static const char *minimal_request =
    "{"
    "    \"format_version\": 1,"
    "    \"target\": \"iptables\","
    "    \"configuration\": {"
    "        \"firewall\": {"
    "            \"family\": {"
    "                \"inet\": {"
    "                    \"filter\": ["
    "                        {"
    "                            \"name\": \"edge-in\","
    "                            \"term\": ["
    "                                {"
    "                                    \"name\": \"allow-all\","
    "                                    \"then\": {"
    "                                        \"accept\": true"
    "                                    }"
    "                                }"
    "                            ]"
    "                        }"
    "                    ]"
    "                }"
    "            }"
    "        },"
    "        \"interfaces\": {"
    "            \"interface\": ["
    "                {"
    "                    \"name\": \"eth0\","
    "                    \"unit\": ["
    "                        {"
    "                            \"name\": \"0\","
    "                            \"family\": {"
    "                                \"inet\": {"
    "                                    \"filter\": {"
    "                                        \"input\": \"edge-in\""
    "                                    }"
    "                                }"
    "                            }"
    "                        }"
    "                    ]"
    "                }"
    "            ]"
    "        }"
    "    }"
    "}";

static const char *minimal_configuration =
    "{"
    "    \"firewall\": {"
    "        \"family\": {"
    "            \"inet\": {"
    "                \"filter\": ["
    "                    {"
    "                        \"name\": \"edge-in\","
    "                        \"term\": ["
    "                            {"
    "                                \"name\": \"allow-all\","
    "                                \"then\": {"
    "                                    \"accept\": true"
    "                                }"
    "                            }"
    "                        ]"
    "                    }"
    "                ]"
    "            }"
    "        }"
    "    },"
    "    \"interfaces\": {"
    "        \"interface\": ["
    "            {"
    "                \"name\": \"eth0\","
    "                \"unit\": ["
    "                    {"
    "                        \"name\": \"0\","
    "                        \"family\": {"
    "                            \"inet\": {"
    "                                \"filter\": {"
    "                                    \"input\": \"edge-in\""
    "                                }"
    "                            }"
    "                        }"
    "                    }"
    "                ]"
    "            }"
    "        ]"
    "    }"
    "}";

static const char *matched_request =
    "{"
    "    \"format_version\": 1,"
    "    \"target\": \"iptables\","
    "    \"configuration\": {"
    "        \"firewall\": {"
    "            \"family\": {"
    "                \"inet\": {"
    "                    \"filter\": ["
    "                        {"
    "                            \"name\": \"edge-in\","
    "                            \"term\": ["
    "                                {"
    "                                    \"name\": \"allow-https\","
    "                                    \"from\": {"
    "                                        \"destination-port\": 443,"
    "                                        \"protocol\": \"tcp\","
    "                                        \"source-address\": \"192.0.2.129/24\","
    "                                        \"destination-address\": \"198.51.100.10\","
    "                                        \"source-port\": 1024"
    "                                    },"
    "                                    \"then\": {"
    "                                        \"accept\": true"
    "                                    }"
    "                                }"
    "                            ]"
    "                        }"
    "                    ]"
    "                }"
    "            }"
    "        },"
    "        \"interfaces\": {"
    "            \"interface\": ["
    "                {"
    "                    \"name\": \"eth0\","
    "                    \"unit\": ["
    "                        {"
    "                            \"name\": \"0\","
    "                            \"family\": {"
    "                                \"inet\": {"
    "                                    \"filter\": {"
    "                                        \"input\": \"edge-in\""
    "                                    }"
    "                                }"
    "                            }"
    "                        }"
    "                    ]"
    "                }"
    "            ]"
    "        }"
    "    }"
    "}";

static const char *expected_restore_input =
    "*filter\n"
    ":JUTRANS-edge-in - [0:0]\n"
    "-A JUTRANS-edge-in -j ACCEPT\n"
    "-A JUTRANS-edge-in -j DROP\n"
    "-I INPUT 1 -i eth0 -j JUTRANS-edge-in\n"
    "-I FORWARD 1 -i eth0 -j JUTRANS-edge-in\n"
    "COMMIT\n";

static const char *expected_matched_restore_input =
    "*filter\n"
    ":JUTRANS-edge-in - [0:0]\n"
    "-A JUTRANS-edge-in -s 192.0.2.0/24 -d 198.51.100.10/32 -p tcp "
    "--sport 1024 --dport 443 -j ACCEPT\n"
    "-A JUTRANS-edge-in -j DROP\n"
    "-I INPUT 1 -i eth0 -j JUTRANS-edge-in\n"
    "-I FORWARD 1 -i eth0 -j JUTRANS-edge-in\n"
    "COMMIT\n";

static int test_minimal_accept_request_produces_plan(void)
{
    jutrans_result *result;
    const jutrans_plan *plan;
    const jutrans_plan_item *item;
    const char *standard_input;
    size_t standard_input_length;

    result = jutrans_translate_request(
        minimal_request,
        strlen(minimal_request));
    CHECK(result != NULL);
    CHECK(jutrans_result_get_status(result) == JUTRANS_STATUS_OK);

    plan = jutrans_result_get_plan(result);
    CHECK(plan != NULL);
    CHECK(strcmp(jutrans_plan_target(plan), "iptables") == 0);
    CHECK(jutrans_plan_item_count(plan) == 1);

    item = jutrans_plan_item_at(plan, 0);
    CHECK(item != NULL);
    CHECK(jutrans_plan_item_get_kind(item) == JUTRANS_PLAN_ITEM_COMMAND);
    CHECK(strcmp(
              jutrans_plan_command_executable(item),
              "iptables-restore") == 0);
    CHECK(jutrans_plan_command_argument_count(item) == 1);
    CHECK(strcmp(
              jutrans_plan_command_argument(item, 0),
              "--noflush") == 0);

    standard_input = jutrans_plan_command_standard_input(
        item,
        &standard_input_length);
    CHECK(standard_input != NULL);
    CHECK(standard_input_length == strlen(expected_restore_input));
    CHECK(memcmp(
              standard_input,
              expected_restore_input,
              standard_input_length) == 0);

    jutrans_result_destroy(result);
    return 1;
}

static int test_accept_term_matches_render_in_fixed_order(void)
{
    jutrans_result *result;
    const jutrans_plan *plan;
    const jutrans_plan_item *item;
    const char *standard_input;
    size_t standard_input_length;

    result = jutrans_translate_request(
        matched_request,
        strlen(matched_request));
    CHECK(result != NULL);
    CHECK(jutrans_result_get_status(result) == JUTRANS_STATUS_OK);

    plan = jutrans_result_get_plan(result);
    CHECK(plan != NULL);
    item = jutrans_plan_item_at(plan, 0);
    CHECK(item != NULL);
    standard_input = jutrans_plan_command_standard_input(
        item,
        &standard_input_length);
    CHECK(standard_input != NULL);
    CHECK(standard_input_length == strlen(expected_matched_restore_input));
    CHECK(memcmp(
              standard_input,
              expected_matched_restore_input,
              standard_input_length) == 0);

    jutrans_result_destroy(result);
    return 1;
}

static int test_successful_results_own_independent_plans(void)
{
    jutrans_result *first;
    jutrans_result *second;
    const jutrans_plan *first_plan;
    const jutrans_plan *second_plan;
    const jutrans_plan_item *second_item;
    const char *standard_input;

    first = jutrans_translate_request(
        minimal_request,
        strlen(minimal_request));
    second = jutrans_translate_request(
        minimal_request,
        strlen(minimal_request));
    CHECK(first != NULL);
    CHECK(second != NULL);

    first_plan = jutrans_result_get_plan(first);
    second_plan = jutrans_result_get_plan(second);
    CHECK(first_plan != NULL);
    CHECK(second_plan != NULL);
    CHECK(first_plan != second_plan);

    jutrans_result_destroy(first);

    CHECK(jutrans_plan_item_count(second_plan) == 1);
    second_item = jutrans_plan_item_at(second_plan, 0);
    CHECK(second_item != NULL);
    standard_input = jutrans_plan_command_standard_input(second_item, NULL);
    CHECK(standard_input != NULL);
    CHECK(strcmp(standard_input, expected_restore_input) == 0);

    jutrans_result_destroy(second);
    return 1;
}

static int test_marking_successful_result_as_failure_clears_plan(void)
{
    jutrans_result *result;
    jutrans_plan *plan;

    result = jutrans_result_create(JUTRANS_STATUS_OK, "translation succeeded");
    plan = jutrans_plan_create("iptables");
    CHECK(result != NULL);
    CHECK(plan != NULL);
    CHECK(jutrans_result_attach_plan(result, plan));
    CHECK(jutrans_result_get_plan(result) == plan);

    CHECK(jutrans_result_set_failure(
              result,
              JUTRANS_STATUS_INTERNAL_ERROR,
              "translation failed",
              "configuration.firewall"));

    CHECK(jutrans_result_get_status(result) ==
          JUTRANS_STATUS_INTERNAL_ERROR);
    CHECK(jutrans_result_get_plan(result) == NULL);

    jutrans_result_destroy(result);
    return 1;
}

static int test_match_conditions_require_versioned_descriptor(void)
{
    jutrans_firewall *firewall;
    jutrans_result *error;
    jutrans_firewall_match_conditions conditions;
    const char *unchanged = "unchanged";

    error = NULL;
    firewall = jutrans_firewall_parse(
        minimal_configuration,
        strlen(minimal_configuration),
        &error);
    CHECK(firewall != NULL);
    CHECK(error == NULL);

    memset(&conditions, 0, sizeof(conditions));
    conditions.abi_version = JUTRANS_ABI_VERSION;
    conditions.struct_size = sizeof(conditions);
    CHECK(jutrans_firewall_term_get_matches(firewall, 0, &conditions));
    CHECK(conditions.abi_version == JUTRANS_ABI_VERSION);
    CHECK(conditions.struct_size == sizeof(conditions));
    CHECK(conditions.source_address == NULL);
    CHECK(conditions.destination_address == NULL);
    CHECK(conditions.protocol == NULL);
    CHECK(conditions.source_port == 0);
    CHECK(conditions.destination_port == 0);

    conditions.abi_version = JUTRANS_ABI_VERSION + 1;
    conditions.source_address = unchanged;
    CHECK(!jutrans_firewall_term_get_matches(firewall, 0, &conditions));
    CHECK(conditions.source_address == unchanged);

    conditions.abi_version = JUTRANS_ABI_VERSION;
    conditions.struct_size = sizeof(conditions) - 1;
    CHECK(!jutrans_firewall_term_get_matches(firewall, 0, &conditions));
    CHECK(conditions.abi_version == JUTRANS_ABI_VERSION);
    CHECK(conditions.struct_size == sizeof(conditions) - 1);
    CHECK(conditions.source_address == unchanged);

    jutrans_firewall_destroy(firewall);
    return 1;
}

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

static int test_translation_request_rejects_duplicate_json_keys(void)
{
    char request[4096];
    size_t inner_length;
    int written;
    jutrans_result *result;

    written = snprintf(
        request,
        sizeof(request),
        "{"
        "\"format_version\":1,"
        "\"target\":\"bogus\","
        "\"target\":\"iptables\","
        "\"configuration\":%s"
        "}",
        minimal_configuration);
    CHECK(written > 0 && (size_t)written < sizeof(request));
    result = jutrans_translate_request(request, (size_t)written);
    CHECK(result != NULL);
    CHECK(jutrans_result_get_status(result) == JUTRANS_STATUS_INVALID_JSON);
    CHECK(jutrans_result_get_plan(result) == NULL);
    jutrans_result_destroy(result);

    inner_length = strlen(minimal_configuration) - 2;
    written = snprintf(
        request,
        sizeof(request),
        "{"
        "\"format_version\":1,"
        "\"target\":\"iptables\","
        "\"configuration\":{\"firewall\":null,%.*s}"
        "}",
        (int)inner_length,
        minimal_configuration + 1);
    CHECK(written > 0 && (size_t)written < sizeof(request));
    result = jutrans_translate_request(request, (size_t)written);
    CHECK(result != NULL);
    CHECK(jutrans_result_get_status(result) == JUTRANS_STATUS_INVALID_JSON);
    CHECK(jutrans_result_get_plan(result) == NULL);
    jutrans_result_destroy(result);
    return 1;
}

static int test_request_parse_uses_strict_shared_json_decoding(void)
{
    static const char invalid_utf8[] =
        "{\"format_version\":1,\"target\":\"\xFF\","
        "\"configuration\":{}}";
    static const char *invalid_documents[] = {
        "",
        "{\"format_version\":1",
        "{} trailing",
        invalid_utf8
    };
    static const char *valid_document =
        "{"
        "\"format_version\":1,"
        "\"target\":\"iptables\","
        "\"configuration\":{\"arbitrary\":{\"nested\":true}}"
        "}";
    size_t index;

    for (index = 0;
         index < sizeof(invalid_documents) / sizeof(invalid_documents[0]);
         index++) {
        jutrans_request *request;
        jutrans_result *error;

        error = NULL;
        request = jutrans_request_parse(
            invalid_documents[index],
            strlen(invalid_documents[index]),
            &error);
        CHECK(request == NULL);
        CHECK(error != NULL);
        CHECK(jutrans_result_get_status(error) ==
              JUTRANS_STATUS_INVALID_JSON);
        CHECK(jutrans_result_get_path(error) == NULL);
        jutrans_result_destroy(error);
    }

    {
        jutrans_request *request;
        jutrans_result *error;
        size_t configuration_length;

        error = NULL;
        request = jutrans_request_parse(
            valid_document,
            strlen(valid_document),
            &error);
        CHECK(request != NULL);
        CHECK(error == NULL);
        CHECK(jutrans_request_get_configuration(
                  request,
                  &configuration_length) != NULL);
        CHECK(configuration_length > 0);
        jutrans_request_destroy(request);
    }
    return 1;
}

static int test_failure_result_rejects_attaching_plan(void)
{
    jutrans_result *result;
    jutrans_plan *plan;

    result = jutrans_result_create(
        JUTRANS_STATUS_INVALID_ARGUMENT,
        "invalid argument");
    plan = jutrans_plan_create("iptables");
    CHECK(result != NULL);
    CHECK(plan != NULL);

    CHECK(!jutrans_result_attach_plan(result, plan));
    CHECK(jutrans_result_get_plan(result) == NULL);

    jutrans_plan_destroy(plan);
    jutrans_result_destroy(result);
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
          JUTRANS_STATUS_INTERNAL_ERROR);
    jutrans_result_destroy(mapped);
    return 1;
}

static int expect_firewall_failure(
    const char *configuration,
    jutrans_status expected_status,
    const char *expected_path)
{
    jutrans_firewall *firewall;
    jutrans_result *error;
    const char *path;

    error = NULL;
    firewall = jutrans_firewall_parse(
        configuration,
        strlen(configuration),
        &error);
    CHECK(firewall == NULL);
    CHECK(error != NULL);
    if (jutrans_result_get_status(error) != expected_status) {
        fprintf(
            stderr,
            "unexpected status %d (expected %d): %s\n",
            (int)jutrans_result_get_status(error),
            (int)expected_status,
            jutrans_result_get_message(error));
        jutrans_result_destroy(error);
        return 0;
    }
    path = jutrans_result_get_path(error);
    if (expected_path == NULL) {
        CHECK(path == NULL);
    } else {
        if (path == NULL || strcmp(path, expected_path) != 0) {
            fprintf(
                stderr,
                "unexpected path '%s' (expected '%s')\n",
                path == NULL ? "(null)" : path,
                expected_path);
            jutrans_result_destroy(error);
            return 0;
        }
    }
    jutrans_result_destroy(error);
    return 1;
}

static int test_firewall_schema_reports_structural_failures(void)
{
    static const char missing_then[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"
        "\"name\":\"edge-in\","
        "\"term\":[{\"name\":\"allow-all\"}]"
        "}]}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"eth0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"edge-in\"}}}}]}]}}";
    static const char unknown_match_field[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"
        "\"name\":\"edge-in\","
        "\"term\":[{\"name\":\"allow-all\","
        "\"from\":{\"protocol\":\"tcp\",\"bogus\":true},"
        "\"then\":{\"accept\":true}}]"
        "}]}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"eth0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"edge-in\"}}}}]}]}}";
    static const char wrong_match_type[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"
        "\"name\":\"edge-in\","
        "\"term\":[{\"name\":\"allow-all\","
        "\"from\":{\"protocol\":\"tcp\",\"source-port\":\"443\"},"
        "\"then\":{\"accept\":true}}]"
        "}]}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"eth0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"edge-in\"}}}}]}]}}";
    static const char duplicate_term_identity[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"
        "\"name\":\"edge-in\","
        "\"term\":["
        "{\"name\":\"allow-all\",\"then\":{\"accept\":true}},"
        "{\"name\":\"allow-all\",\"then\":{\"discard\":true}}"
        "]}]}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"eth0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"edge-in\"}}}}]}]}}";
    static const char empty_terms[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"
        "\"name\":\"edge-in\",\"term\":[]"
        "}]}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"eth0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"edge-in\"}}}}]}]}}";
    static const char wrong_filter_shape[] =
        "{\"firewall\":{\"family\":{\"inet\":{\"filter\":{"
        "\"name\":\"edge-in\"}"
        "}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"eth0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"edge-in\"}}}}]}]}}";

    if (!expect_firewall_failure(
            missing_then,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow-all/then") ||
        !expect_firewall_failure(
            unknown_match_field,
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow-all/from/"
            "bogus") ||
        !expect_firewall_failure(
            wrong_match_type,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow-all/from/"
            "source-port") ||
        !expect_firewall_failure(
            duplicate_term_identity,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow-all") ||
        !expect_firewall_failure(
            empty_terms,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term") ||
        !expect_firewall_failure(
            wrong_filter_shape,
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter")) {
        return 0;
    }
    return 1;
}

static int expect_firewall_term_failure(
    const char *term_json,
    jutrans_status expected_status,
    const char *expected_path)
{
    char configuration[4096];
    int written;

    written = snprintf(
        configuration,
        sizeof(configuration),
        "{"
        "\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"
        "\"name\":\"edge-in\",\"term\":[%s]"
        "}]}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"eth0\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"edge-in\"}}}}]}]}"
        "}",
        term_json);
    CHECK(written > 0 && (size_t)written < sizeof(configuration));
    return expect_firewall_failure(
        configuration,
        expected_status,
        expected_path);
}

static int expect_firewall_attachment_failure(
    const char *unit_name,
    const char *input_name,
    jutrans_status expected_status,
    const char *expected_path)
{
    char configuration[4096];
    int written;

    written = snprintf(
        configuration,
        sizeof(configuration),
        "{"
        "\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"
        "\"name\":\"edge-in\","
        "\"term\":[{\"name\":\"allow-all\","
        "\"then\":{\"accept\":true}}]"
        "}]}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"eth0\","
        "\"unit\":[{\"name\":\"%s\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"%s\"}}}}]}]}"
        "}",
        unit_name,
        input_name);
    CHECK(written > 0 && (size_t)written < sizeof(configuration));
    return expect_firewall_failure(
        configuration,
        expected_status,
        expected_path);
}

static int expect_firewall_name_failure(
    const char *filter_name,
    const char *interface_name,
    jutrans_status expected_status,
    const char *expected_path)
{
    char configuration[4096];
    int written;

    written = snprintf(
        configuration,
        sizeof(configuration),
        "{"
        "\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"
        "\"name\":\"%s\","
        "\"term\":[{\"name\":\"allow-all\","
        "\"then\":{\"accept\":true}}]"
        "}]}}},"
        "\"interfaces\":{\"interface\":[{\"name\":\"%s\","
        "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"
        "\"filter\":{\"input\":\"%s\"}}}}]}]}"
        "}",
        filter_name,
        interface_name,
        filter_name);
    CHECK(written > 0 && (size_t)written < sizeof(configuration));
    return expect_firewall_failure(
        configuration,
        expected_status,
        expected_path);
}

static int test_firewall_semantic_validation_remains_local(void)
{
    if (!expect_firewall_term_failure(
            "{\"name\":\"allow\","
            "\"from\":{\"source-address\":\"999.0.0.1\"},"
            "\"then\":{\"accept\":true}}",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow/from/"
            "source-address") ||
        !expect_firewall_term_failure(
            "{\"name\":\"allow\","
            "\"from\":{\"source-port\":443},"
            "\"then\":{\"accept\":true}}",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow/from/"
            "source-port") ||
        !expect_firewall_term_failure(
            "{\"name\":\"allow\","
            "\"from\":{\"protocol\":\"tcp\",\"source-port\":65536},"
            "\"then\":{\"accept\":true}}",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow/from/"
            "source-port") ||
        !expect_firewall_term_failure(
            "{\"name\":\"allow\","
            "\"from\":{\"protocol\":\"icmp\"},"
            "\"then\":{\"accept\":true}}",
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow/from/"
            "protocol") ||
        !expect_firewall_term_failure(
            "{\"name\":\"allow\",\"from\":{},"
            "\"then\":{\"accept\":true}}",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow/from") ||
        !expect_firewall_term_failure(
            "{\"name\":\"allow\",\"then\":{}}",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow/then") ||
        !expect_firewall_term_failure(
            "{\"name\":\"allow\",\"then\":{\"accept\":false}}",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow/then/"
            "accept") ||
        !expect_firewall_term_failure(
            "{\"name\":\"allow\",\"then\":{\"discard\":true}}",
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "/firewall/family/inet/filter/edge-in/term/allow/then/"
            "discard") ||
        !expect_firewall_attachment_failure(
            "1",
            "edge-in",
            JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION,
            "/interfaces/interface/eth0/unit/1/name") ||
        !expect_firewall_attachment_failure(
            "0",
            "missing",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/interfaces/interface/eth0/unit/0/family/inet/filter/"
            "input") ||
        !expect_firewall_name_failure(
            "-bad",
            "eth0",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/firewall/family/inet/filter/-bad/name") ||
        !expect_firewall_name_failure(
            "edge-in",
            "eth0!",
            JUTRANS_STATUS_INVALID_CONFIGURATION,
            "/interfaces/interface/eth0!/name")) {
        return 0;
    }
    return 1;
}

int main(void)
{
    int passed = 1;

    passed = test_minimal_accept_request_produces_plan() && passed;
    passed = test_accept_term_matches_render_in_fixed_order() && passed;
    passed = test_successful_results_own_independent_plans() && passed;
    passed = test_marking_successful_result_as_failure_clears_plan() && passed;
    passed = test_match_conditions_require_versioned_descriptor() && passed;
    passed = test_config_parse_rejects_duplicate_json_keys() && passed;
    passed = test_config_parse_navigates_typed_tree() && passed;
    passed = test_config_parse_maps_invalid_inputs_and_paths() && passed;
    passed = test_translation_request_rejects_duplicate_json_keys() && passed;
    passed = test_request_parse_uses_strict_shared_json_decoding() && passed;
    passed = test_failure_result_rejects_attaching_plan() && passed;
    passed = test_shared_juconf_results_map_to_jutrans() && passed;
    passed = test_firewall_schema_reports_structural_failures() && passed;
    passed = test_firewall_semantic_validation_remains_local() && passed;

    return passed ? 0 : 1;
}
