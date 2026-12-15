#ifndef JUTRANS_PLAN_H
#define JUTRANS_PLAN_H

#include <stddef.h>

#ifndef JUTRANS_ABI_VERSION
#define JUTRANS_ABI_VERSION 1
#endif

#ifndef JUTRANS_API
#if defined(_WIN32)
#if defined(JUTRANS_BUILD_SHARED)
#define JUTRANS_API __declspec(dllexport)
#else
#define JUTRANS_API
#endif
#elif defined(__GNUC__) && defined(JUTRANS_BUILD_SHARED)
#define JUTRANS_API __attribute__((visibility("default")))
#else
#define JUTRANS_API
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct jutrans_plan jutrans_plan;
typedef struct jutrans_plan_item jutrans_plan_item;

typedef enum jutrans_plan_item_kind {
    JUTRANS_PLAN_ITEM_COMMAND = 1
} jutrans_plan_item_kind;

JUTRANS_API jutrans_plan *jutrans_plan_create(const char *target);
JUTRANS_API int jutrans_plan_append_command(
    jutrans_plan *plan,
    const char *executable,
    const char *const *arguments,
    size_t argument_count,
    const char *standard_input,
    size_t standard_input_length);

JUTRANS_API const char *jutrans_plan_target(const jutrans_plan *plan);
JUTRANS_API size_t jutrans_plan_item_count(const jutrans_plan *plan);
JUTRANS_API const jutrans_plan_item *jutrans_plan_item_at(
    const jutrans_plan *plan,
    size_t index);
JUTRANS_API jutrans_plan_item_kind jutrans_plan_item_get_kind(
    const jutrans_plan_item *item);
JUTRANS_API const char *jutrans_plan_command_executable(
    const jutrans_plan_item *item);
JUTRANS_API size_t jutrans_plan_command_argument_count(
    const jutrans_plan_item *item);
JUTRANS_API const char *jutrans_plan_command_argument(
    const jutrans_plan_item *item,
    size_t index);
JUTRANS_API const char *jutrans_plan_command_standard_input(
    const jutrans_plan_item *item,
    size_t *length);
JUTRANS_API void jutrans_plan_destroy(jutrans_plan *plan);

#ifdef __cplusplus
}
#endif

#endif

#if defined(JUTRANS_PLAN_IMPLEMENTATION) || defined(JUTRANS_IMPLEMENTATION)
#ifndef JUTRANS_PLAN_IMPLEMENTATION_INCLUDED
#define JUTRANS_PLAN_IMPLEMENTATION_INCLUDED

#include <stdlib.h>
#include <string.h>

typedef struct jutrans_plan_command {
    char *executable;
    char **arguments;
    size_t argument_count;
    char *standard_input;
    size_t standard_input_length;
} jutrans_plan_command;

struct jutrans_plan_item {
    jutrans_plan_item_kind kind;
    union {
        jutrans_plan_command command;
    } data;
};

struct jutrans_plan {
    char *target;
    jutrans_plan_item *items;
    size_t item_count;
    size_t item_capacity;
};

static char *jutrans_plan_copy_string(const char *value)
{
    size_t length;
    char *copy;

    if (value == NULL) {
        return NULL;
    }

    length = strlen(value);
    copy = (char *)malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, value, length + 1);
    return copy;
}

static void jutrans_plan_command_release(jutrans_plan_command *command)
{
    size_t index;

    if (command == NULL) {
        return;
    }

    free(command->executable);
    for (index = 0; index < command->argument_count; index++) {
        free(command->arguments[index]);
    }
    free(command->arguments);
    free(command->standard_input);
    memset(command, 0, sizeof(*command));
}

JUTRANS_API jutrans_plan *jutrans_plan_create(const char *target)
{
    jutrans_plan *plan;

    if (target == NULL || target[0] == '\0') {
        return NULL;
    }

    plan = (jutrans_plan *)calloc(1, sizeof(*plan));
    if (plan == NULL) {
        return NULL;
    }

    plan->target = jutrans_plan_copy_string(target);
    if (plan->target == NULL) {
        free(plan);
        return NULL;
    }

    return plan;
}

JUTRANS_API int jutrans_plan_append_command(
    jutrans_plan *plan,
    const char *executable,
    const char *const *arguments,
    size_t argument_count,
    const char *standard_input,
    size_t standard_input_length)
{
    jutrans_plan_item item;
    jutrans_plan_item *resized;
    size_t index;
    size_t new_capacity;

    if (plan == NULL || executable == NULL || executable[0] == '\0') {
        return 0;
    }
    if (argument_count > 0 && arguments == NULL) {
        return 0;
    }
    if (standard_input_length > 0 && standard_input == NULL) {
        return 0;
    }

    memset(&item, 0, sizeof(item));
    item.kind = JUTRANS_PLAN_ITEM_COMMAND;
    item.data.command.executable = jutrans_plan_copy_string(executable);
    if (item.data.command.executable == NULL) {
        return 0;
    }

    if (argument_count > 0) {
        item.data.command.arguments = (char **)calloc(
            argument_count,
            sizeof(*item.data.command.arguments));
        if (item.data.command.arguments == NULL) {
            jutrans_plan_command_release(&item.data.command);
            return 0;
        }
        item.data.command.argument_count = argument_count;
        for (index = 0; index < argument_count; index++) {
            if (arguments[index] == NULL) {
                jutrans_plan_command_release(&item.data.command);
                return 0;
            }
            item.data.command.arguments[index] = jutrans_plan_copy_string(
                arguments[index]);
            if (item.data.command.arguments[index] == NULL) {
                jutrans_plan_command_release(&item.data.command);
                return 0;
            }
        }
    }

    if (standard_input_length > 0) {
        item.data.command.standard_input = (char *)malloc(
            standard_input_length + 1);
        if (item.data.command.standard_input == NULL) {
            jutrans_plan_command_release(&item.data.command);
            return 0;
        }
        memcpy(
            item.data.command.standard_input,
            standard_input,
            standard_input_length);
        item.data.command.standard_input[standard_input_length] = '\0';
        item.data.command.standard_input_length = standard_input_length;
    }

    if (plan->item_count == plan->item_capacity) {
        new_capacity = plan->item_capacity == 0 ? 1 : plan->item_capacity * 2;
        resized = (jutrans_plan_item *)realloc(
            plan->items,
            new_capacity * sizeof(*resized));
        if (resized == NULL) {
            jutrans_plan_command_release(&item.data.command);
            return 0;
        }
        plan->items = resized;
        plan->item_capacity = new_capacity;
    }

    plan->items[plan->item_count] = item;
    plan->item_count++;
    return 1;
}

JUTRANS_API const char *jutrans_plan_target(const jutrans_plan *plan)
{
    if (plan == NULL) {
        return NULL;
    }
    return plan->target;
}

JUTRANS_API size_t jutrans_plan_item_count(const jutrans_plan *plan)
{
    if (plan == NULL) {
        return 0;
    }
    return plan->item_count;
}

JUTRANS_API const jutrans_plan_item *jutrans_plan_item_at(
    const jutrans_plan *plan,
    size_t index)
{
    if (plan == NULL || index >= plan->item_count) {
        return NULL;
    }
    return &plan->items[index];
}

JUTRANS_API jutrans_plan_item_kind jutrans_plan_item_get_kind(
    const jutrans_plan_item *item)
{
    if (item == NULL) {
        return 0;
    }
    return item->kind;
}

JUTRANS_API const char *jutrans_plan_command_executable(
    const jutrans_plan_item *item)
{
    if (item == NULL || item->kind != JUTRANS_PLAN_ITEM_COMMAND) {
        return NULL;
    }
    return item->data.command.executable;
}

JUTRANS_API size_t jutrans_plan_command_argument_count(
    const jutrans_plan_item *item)
{
    if (item == NULL || item->kind != JUTRANS_PLAN_ITEM_COMMAND) {
        return 0;
    }
    return item->data.command.argument_count;
}

JUTRANS_API const char *jutrans_plan_command_argument(
    const jutrans_plan_item *item,
    size_t index)
{
    if (item == NULL || item->kind != JUTRANS_PLAN_ITEM_COMMAND ||
        index >= item->data.command.argument_count) {
        return NULL;
    }
    return item->data.command.arguments[index];
}

JUTRANS_API const char *jutrans_plan_command_standard_input(
    const jutrans_plan_item *item,
    size_t *length)
{
    if (length != NULL) {
        *length = 0;
    }
    if (item == NULL || item->kind != JUTRANS_PLAN_ITEM_COMMAND) {
        return NULL;
    }
    if (length != NULL) {
        *length = item->data.command.standard_input_length;
    }
    return item->data.command.standard_input;
}

JUTRANS_API void jutrans_plan_destroy(jutrans_plan *plan)
{
    size_t index;

    if (plan == NULL) {
        return;
    }

    for (index = 0; index < plan->item_count; index++) {
        if (plan->items[index].kind == JUTRANS_PLAN_ITEM_COMMAND) {
            jutrans_plan_command_release(&plan->items[index].data.command);
        }
    }
    free(plan->items);
    free(plan->target);
    free(plan);
}

#endif
#endif
