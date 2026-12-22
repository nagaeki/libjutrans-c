#include <jutrans/plan.h>

#include "test_support.h"

#include <string.h>

static int test_plan_preserves_command_data(void)
{
    jutrans_plan *plan;
    const jutrans_plan_item *item;
    const char *arguments[] = {"--noflush", "--verbose"};
    const char *standard_input;
    size_t standard_input_length;

    plan = jutrans_plan_create("iptables");
    CHECK(plan != NULL);
    CHECK(strcmp(jutrans_plan_target(plan), "iptables") == 0);
    CHECK(jutrans_plan_item_count(plan) == 0);

    CHECK(jutrans_plan_append_command(
        plan,
        "iptables-restore",
        arguments,
        2,
        "rules\n",
        6));
    CHECK(jutrans_plan_item_count(plan) == 1);

    item = jutrans_plan_item_at(plan, 0);
    CHECK(item != NULL);
    CHECK(jutrans_plan_item_get_kind(item) == JUTRANS_PLAN_ITEM_COMMAND);
    CHECK(strcmp(
              jutrans_plan_command_executable(item),
              "iptables-restore") == 0);
    CHECK(jutrans_plan_command_argument_count(item) == 2);
    CHECK(strcmp(
              jutrans_plan_command_argument(item, 0),
              "--noflush") == 0);
    CHECK(strcmp(
              jutrans_plan_command_argument(item, 1),
              "--verbose") == 0);

    standard_input = jutrans_plan_command_standard_input(
        item,
        &standard_input_length);
    CHECK(standard_input != NULL);
    CHECK(standard_input_length == 6);
    CHECK(memcmp(standard_input, "rules\n", 6) == 0);

    jutrans_plan_destroy(plan);
    return 1;
}

int main(void)
{
    int passed = 1;

    passed = test_plan_preserves_command_data() && passed;

    return passed ? 0 : 1;
}
