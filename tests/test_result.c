#include <jutrans/result.h>

#include "test_support.h"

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

    passed =
        test_marking_successful_result_as_failure_clears_plan() && passed;
    passed = test_failure_result_rejects_attaching_plan() && passed;

    return passed ? 0 : 1;
}
