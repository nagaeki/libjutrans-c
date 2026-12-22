#include <jutrans/firewall/actions.h>
#include <jutrans/firewall/attachments.h>
#include <jutrans/firewall/filters.h>
#include <jutrans/firewall/match.h>
#include <jutrans/firewall/terms.h>

#include "test_support.h"

#include <string.h>

static int test_firewall_exposes_public_policy_model(void)
{
    jutrans_firewall *firewall;
    jutrans_result *error;
    jutrans_firewall_match_conditions conditions;
    const char *unchanged = "unchanged";

    error = NULL;
    firewall = jutrans_firewall_parse(
        TEST_MINIMAL_CONFIGURATION,
        strlen(TEST_MINIMAL_CONFIGURATION),
        &error);
    CHECK(firewall != NULL);
    CHECK(error == NULL);
    CHECK(strcmp(jutrans_firewall_filter_name(firewall), "edge-in") == 0);
    CHECK(strcmp(
              jutrans_firewall_attachment_interface_name(firewall),
              "eth0") == 0);
    CHECK(jutrans_firewall_term_count(firewall) == 1);
    CHECK(strcmp(jutrans_firewall_term_name(firewall, 0), "allow-all") == 0);
    CHECK(jutrans_firewall_term_get_action(firewall, 0) ==
          JUTRANS_FIREWALL_TERMINAL_ACTION_ACCEPT);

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

    passed = test_firewall_exposes_public_policy_model() && passed;
    passed = test_firewall_schema_reports_structural_failures() && passed;
    passed = test_firewall_semantic_validation_remains_local() && passed;

    return passed ? 0 : 1;
}
