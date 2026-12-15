#ifndef JUTRANS_JUTRANS_H
#define JUTRANS_JUTRANS_H

#include <jutrans/config.h>
#include <jutrans/firewall.h>
#include <jutrans/iptables.h>
#include <jutrans/plan.h>
#include <jutrans/request.h>
#include <jutrans/result.h>

#ifdef __cplusplus
extern "C" {
#endif

JUTRANS_API jutrans_result *jutrans_translate_request(
    const char *json,
    size_t length);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_JUTRANS_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_JUTRANS_IMPLEMENTATION_INCLUDED
#define JUTRANS_JUTRANS_IMPLEMENTATION_INCLUDED

#include <string.h>

JUTRANS_API jutrans_result *jutrans_translate_request(
    const char *json,
    size_t length)
{
    jutrans_request *request;
    jutrans_result *error;
    jutrans_result *result;
    const char *target;

    error = NULL;
    request = jutrans_request_parse(json, length, &error);
    if (request == NULL) {
        if (error != NULL) {
            return error;
        }
        return jutrans_result_create(
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to parse Translation Request");
    }

    target = jutrans_request_get_target(request);
    if (target != NULL && strcmp(target, "iptables") == 0) {
        result = jutrans_iptables_translate(request);
    } else {
        result = jutrans_result_create(
            JUTRANS_STATUS_UNSUPPORTED_TARGET,
            "Target is not supported");
        if (result != NULL) {
            if (!jutrans_result_set_path(result, "target")) {
                jutrans_result_destroy(result);
                result = NULL;
            }
        }
    }

    jutrans_request_destroy(request);
    return result;
}

#endif
#endif
