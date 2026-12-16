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

static int test_configuration_rejects_duplicate_json_keys(void)
{
    static const char *duplicate =
        "{\"duplicate\":true,\"duplicate\":false}";
    static const char *escaped_duplicate =
        "{\"duplicate\":true,\"duplic\\u0061te\":false}";
    jutrans_config_tree *tree;
    jutrans_result *error;

    error = NULL;
    tree = jutrans_config_parse(duplicate, strlen(duplicate), &error);
    CHECK(tree == NULL);
    CHECK(error != NULL);
    CHECK(jutrans_result_get_status(error) == JUTRANS_STATUS_INVALID_JSON);
    jutrans_result_destroy(error);

    error = NULL;
    tree = jutrans_config_parse(
        escaped_duplicate,
        strlen(escaped_duplicate),
        &error);
    CHECK(tree == NULL);
    CHECK(error != NULL);
    CHECK(jutrans_result_get_status(error) == JUTRANS_STATUS_INVALID_JSON);
    jutrans_result_destroy(error);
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

int main(void)
{
    int passed = 1;

    passed = test_minimal_accept_request_produces_plan() && passed;
    passed = test_accept_term_matches_render_in_fixed_order() && passed;
    passed = test_successful_results_own_independent_plans() && passed;
    passed = test_marking_successful_result_as_failure_clears_plan() && passed;
    passed = test_match_conditions_require_versioned_descriptor() && passed;
    passed = test_configuration_rejects_duplicate_json_keys() && passed;
    passed = test_translation_request_rejects_duplicate_json_keys() && passed;
    passed = test_failure_result_rejects_attaching_plan() && passed;

    return passed ? 0 : 1;
}
