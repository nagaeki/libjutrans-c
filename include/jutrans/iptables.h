#ifndef JUTRANS_IPTABLES_H
#define JUTRANS_IPTABLES_H

#include <jutrans/firewall.h>
#include <jutrans/plan.h>
#include <jutrans/request.h>
#include <jutrans/result.h>

#ifdef __cplusplus
extern "C" {
#endif

JUTRANS_API jutrans_result *jutrans_iptables_plan(
    const jutrans_firewall *firewall);
JUTRANS_API jutrans_result *jutrans_iptables_translate(
    const jutrans_request *request);
JUTRANS_API jutrans_result *jutrans_iptables_translate_request(
    const char *json,
    size_t length);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_IPTABLES_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_IPTABLES_IMPLEMENTATION_INCLUDED
#define JUTRANS_IPTABLES_IMPLEMENTATION_INCLUDED

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct jutrans_iptables_buffer {
    char *data;
    size_t length;
    size_t capacity;
} jutrans_iptables_buffer;

static void jutrans_iptables_buffer_release(
    jutrans_iptables_buffer *buffer)
{
    if (buffer == NULL) {
        return;
    }
    free(buffer->data);
    memset(buffer, 0, sizeof(*buffer));
}

static int jutrans_iptables_buffer_reserve(
    jutrans_iptables_buffer *buffer,
    size_t additional)
{
    size_t required;
    size_t new_capacity;
    char *resized;

    if (additional > (size_t)-1 - buffer->length - 1) {
        return 0;
    }
    required = buffer->length + additional + 1;
    if (required <= buffer->capacity) {
        return 1;
    }

    new_capacity = buffer->capacity == 0 ? 128 : buffer->capacity;
    while (new_capacity < required) {
        if (new_capacity > (size_t)-1 / 2) {
            new_capacity = required;
            break;
        }
        new_capacity *= 2;
    }

    resized = (char *)realloc(buffer->data, new_capacity);
    if (resized == NULL) {
        return 0;
    }
    buffer->data = resized;
    buffer->capacity = new_capacity;
    return 1;
}

static int jutrans_iptables_buffer_append_n(
    jutrans_iptables_buffer *buffer,
    const char *value,
    size_t length)
{
    if (!jutrans_iptables_buffer_reserve(buffer, length)) {
        return 0;
    }
    memcpy(buffer->data + buffer->length, value, length);
    buffer->length += length;
    buffer->data[buffer->length] = '\0';
    return 1;
}

static int jutrans_iptables_buffer_append(
    jutrans_iptables_buffer *buffer,
    const char *value)
{
    return jutrans_iptables_buffer_append_n(
        buffer,
        value,
        strlen(value));
}

static int jutrans_iptables_buffer_append_format(
    jutrans_iptables_buffer *buffer,
    const char *format,
    ...)
{
    char text[64];
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    if (length < 0 || (size_t)length >= sizeof(text)) {
        return 0;
    }
    return jutrans_iptables_buffer_append_n(buffer, text, (size_t)length);
}

static jutrans_result *jutrans_iptables_failure(
    jutrans_status status,
    const char *message,
    const char *path)
{
    jutrans_result *result;

    result = jutrans_result_create(status, message);
    if (result != NULL && path != NULL) {
        if (!jutrans_result_set_path(result, path)) {
            jutrans_result_destroy(result);
            return NULL;
        }
    }
    return result;
}

static int jutrans_iptables_render_matches(
    jutrans_iptables_buffer *buffer,
    const jutrans_firewall_match_conditions *conditions)
{
    if (conditions->source_address != NULL) {
        if (!jutrans_iptables_buffer_append(buffer, " -s ") ||
            !jutrans_iptables_buffer_append(
                buffer,
                conditions->source_address)) {
            return 0;
        }
    }
    if (conditions->destination_address != NULL) {
        if (!jutrans_iptables_buffer_append(buffer, " -d ") ||
            !jutrans_iptables_buffer_append(
                buffer,
                conditions->destination_address)) {
            return 0;
        }
    }
    if (conditions->protocol != NULL) {
        if (!jutrans_iptables_buffer_append(buffer, " -p ") ||
            !jutrans_iptables_buffer_append(
                buffer,
                conditions->protocol)) {
            return 0;
        }
    }
    if (conditions->source_port > 0 &&
        !jutrans_iptables_buffer_append_format(
            buffer,
            " --sport %d",
            conditions->source_port)) {
        return 0;
    }
    if (conditions->destination_port > 0 &&
        !jutrans_iptables_buffer_append_format(
            buffer,
            " --dport %d",
            conditions->destination_port)) {
        return 0;
    }
    return 1;
}

static int jutrans_iptables_render_restore(
    const jutrans_firewall *firewall,
    jutrans_iptables_buffer *buffer)
{
    const char *filter_name;
    const char *interface_name;
    size_t term_count;
    size_t index;
    jutrans_firewall_match_conditions conditions;
    jutrans_firewall_terminal_action action;

    filter_name = jutrans_firewall_filter_name(firewall);
    interface_name = jutrans_firewall_attachment_interface_name(firewall);
    term_count = jutrans_firewall_term_count(firewall);
    if (filter_name == NULL || interface_name == NULL || term_count == 0) {
        return 0;
    }

    memset(&conditions, 0, sizeof(conditions));
    conditions.abi_version = JUTRANS_ABI_VERSION;
    conditions.struct_size = sizeof(conditions);

    if (!jutrans_iptables_buffer_append(buffer, "*filter\n:JUTRANS-") ||
        !jutrans_iptables_buffer_append(buffer, filter_name) ||
        !jutrans_iptables_buffer_append(buffer, " - [0:0]\n")) {
        return 0;
    }

    for (index = 0; index < term_count; index++) {
        if (!jutrans_firewall_term_get_matches(
                firewall,
                index,
                &conditions)) {
            return 0;
        }
        action = jutrans_firewall_term_get_action(firewall, index);
        if (action != JUTRANS_FIREWALL_TERMINAL_ACTION_ACCEPT) {
            return 0;
        }

        if (!jutrans_iptables_buffer_append(buffer, "-A JUTRANS-") ||
            !jutrans_iptables_buffer_append(buffer, filter_name) ||
            !jutrans_iptables_render_matches(buffer, &conditions) ||
            !jutrans_iptables_buffer_append(buffer, " -j ACCEPT\n")) {
            return 0;
        }
    }

    if (!jutrans_iptables_buffer_append(buffer, "-A JUTRANS-") ||
        !jutrans_iptables_buffer_append(buffer, filter_name) ||
        !jutrans_iptables_buffer_append(buffer, " -j DROP\n") ||
        !jutrans_iptables_buffer_append(buffer, "-I INPUT 1 -i ") ||
        !jutrans_iptables_buffer_append(buffer, interface_name) ||
        !jutrans_iptables_buffer_append(buffer, " -j JUTRANS-") ||
        !jutrans_iptables_buffer_append(buffer, filter_name) ||
        !jutrans_iptables_buffer_append(buffer, "\n-I FORWARD 1 -i ") ||
        !jutrans_iptables_buffer_append(buffer, interface_name) ||
        !jutrans_iptables_buffer_append(buffer, " -j JUTRANS-") ||
        !jutrans_iptables_buffer_append(buffer, filter_name) ||
        !jutrans_iptables_buffer_append(buffer, "\nCOMMIT\n")) {
        return 0;
    }
    return 1;
}

JUTRANS_API jutrans_result *jutrans_iptables_plan(
    const jutrans_firewall *firewall)
{
    jutrans_iptables_buffer buffer;
    jutrans_plan *plan;
    jutrans_result *result;
    const char *arguments[1];

    if (firewall == NULL) {
        return jutrans_iptables_failure(
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "firewall model is null",
            NULL);
    }

    memset(&buffer, 0, sizeof(buffer));
    if (!jutrans_iptables_render_restore(firewall, &buffer)) {
        jutrans_iptables_buffer_release(&buffer);
        return jutrans_iptables_failure(
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to render iptables restore input",
            NULL);
    }

    plan = jutrans_plan_create("iptables");
    if (plan == NULL) {
        jutrans_iptables_buffer_release(&buffer);
        return jutrans_iptables_failure(
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to allocate Translation Plan",
            NULL);
    }

    arguments[0] = "--noflush";
    if (!jutrans_plan_append_command(
            plan,
            "iptables-restore",
            arguments,
            1,
            buffer.data,
            buffer.length)) {
        jutrans_plan_destroy(plan);
        jutrans_iptables_buffer_release(&buffer);
        return jutrans_iptables_failure(
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to append iptables Command",
            NULL);
    }
    jutrans_iptables_buffer_release(&buffer);

    result = jutrans_result_create(
        JUTRANS_STATUS_OK,
        "Translation completed");
    if (result == NULL) {
        jutrans_plan_destroy(plan);
        return NULL;
    }
    if (!jutrans_result_attach_plan(result, plan)) {
        jutrans_plan_destroy(plan);
        jutrans_result_destroy(result);
        return NULL;
    }
    return result;
}

JUTRANS_API jutrans_result *jutrans_iptables_translate(
    const jutrans_request *request)
{
    const char *target;
    const char *configuration;
    size_t configuration_length;
    jutrans_result *error;
    jutrans_firewall *firewall;
    jutrans_result *result;

    if (request == NULL) {
        return jutrans_iptables_failure(
            JUTRANS_STATUS_INVALID_ARGUMENT,
            "Translation Request is null",
            NULL);
    }

    target = jutrans_request_get_target(request);
    if (target == NULL || strcmp(target, "iptables") != 0) {
        return jutrans_iptables_failure(
            JUTRANS_STATUS_UNSUPPORTED_TARGET,
            "Target is not supported",
            "target");
    }

    configuration = jutrans_request_get_configuration(
        request,
        &configuration_length);
    if (configuration == NULL) {
        return jutrans_iptables_failure(
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Translation Request has no configuration",
            NULL);
    }

    error = NULL;
    firewall = jutrans_firewall_parse(
        configuration,
        configuration_length,
        &error);
    if (firewall == NULL) {
        if (error != NULL) {
            return error;
        }
        return jutrans_iptables_failure(
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to parse firewall configuration",
            NULL);
    }

    result = jutrans_iptables_plan(firewall);
    jutrans_firewall_destroy(firewall);
    return result;
}

JUTRANS_API jutrans_result *jutrans_iptables_translate_request(
    const char *json,
    size_t length)
{
    jutrans_request *request;
    jutrans_result *error;
    jutrans_result *result;

    error = NULL;
    request = jutrans_request_parse(json, length, &error);
    if (request == NULL) {
        if (error != NULL) {
            return error;
        }
        return jutrans_iptables_failure(
            JUTRANS_STATUS_INTERNAL_ERROR,
            "Unable to parse Translation Request",
            NULL);
    }

    result = jutrans_iptables_translate(request);
    jutrans_request_destroy(request);
    return result;
}

#endif
#endif
