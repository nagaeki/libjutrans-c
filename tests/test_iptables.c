#include <jutrans/iptables.h>

#include "test_support.h"

#include <string.h>

static int test_accept_term_matches_render_in_fixed_order(void)
{
    jutrans_result *result;
    const jutrans_plan *plan;
    const jutrans_plan_item *item;
    const char *standard_input;
    size_t standard_input_length;

    result = jutrans_iptables_translate_request(
        TEST_MATCHED_REQUEST,
        strlen(TEST_MATCHED_REQUEST));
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
    CHECK(standard_input_length ==
          strlen(TEST_EXPECTED_MATCHED_RESTORE_INPUT));
    CHECK(memcmp(
              standard_input,
              TEST_EXPECTED_MATCHED_RESTORE_INPUT,
              standard_input_length) == 0);

    jutrans_result_destroy(result);
    return 1;
}

int main(void)
{
    int passed = 1;

    passed = test_accept_term_matches_render_in_fixed_order() && passed;

    return passed ? 0 : 1;
}
