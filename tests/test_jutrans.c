#include <jutrans/jutrans.h>

#include "test_support.h"

#include <string.h>

static int test_minimal_accept_request_produces_plan(void)
{
    jutrans_result *result;
    const jutrans_plan *plan;
    const jutrans_plan_item *item;
    const char *standard_input;
    size_t standard_input_length;

    result = jutrans_translate_request(
        TEST_MINIMAL_REQUEST,
        strlen(TEST_MINIMAL_REQUEST));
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
    CHECK(standard_input_length == strlen(TEST_EXPECTED_RESTORE_INPUT));
    CHECK(memcmp(
              standard_input,
              TEST_EXPECTED_RESTORE_INPUT,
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
        TEST_MINIMAL_REQUEST,
        strlen(TEST_MINIMAL_REQUEST));
    second = jutrans_translate_request(
        TEST_MINIMAL_REQUEST,
        strlen(TEST_MINIMAL_REQUEST));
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
    CHECK(strcmp(standard_input, TEST_EXPECTED_RESTORE_INPUT) == 0);

    jutrans_result_destroy(second);
    return 1;
}

static int test_translation_request_rejects_duplicate_json_keys(void)
{
    const char *minimal_configuration = TEST_MINIMAL_CONFIGURATION;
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

static int test_translation_request_rejects_nul_suffixed_target_key(void)
{
    static const char *request =
        "{"
        "\"format_version\":1,"
        "\"target\\u0000evil\":\"iptables\","
        "\"configuration\":{}"
        "}";
    jutrans_result *result;

    result = jutrans_translate_request(request, strlen(request));
    CHECK(result != NULL);
    CHECK(jutrans_result_get_status(result) == JUTRANS_STATUS_INVALID_JSON);
    CHECK(jutrans_result_get_plan(result) == NULL);
    jutrans_result_destroy(result);
    return 1;
}

int main(void)
{
    int passed = 1;

    passed = test_minimal_accept_request_produces_plan() && passed;
    passed = test_successful_results_own_independent_plans() && passed;
    passed =
        test_translation_request_rejects_duplicate_json_keys() && passed;
    passed =
        test_translation_request_rejects_nul_suffixed_target_key() && passed;

    return passed ? 0 : 1;
}
