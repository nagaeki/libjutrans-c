#include <jutrans/request.h>

#include "test_support.h"

#include <string.h>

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

static int test_request_parse_rejects_embedded_nul_object_keys(void)
{
    static const char *invalid_documents[] = {
        "{"
        "\"format_version\":1,"
        "\"target\\u0000evil\":\"iptables\","
        "\"configuration\":{}"
        "}",
        "{"
        "\"format_version\":1,"
        "\"target\":\"iptables\","
        "\"configuration\":{\"bad\\u0000key\":true}"
        "}"
    };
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
    return 1;
}

int main(void)
{
    int passed = 1;

    passed =
        test_request_parse_uses_strict_shared_json_decoding() && passed;
    passed =
        test_request_parse_rejects_embedded_nul_object_keys() && passed;

    return passed ? 0 : 1;
}
