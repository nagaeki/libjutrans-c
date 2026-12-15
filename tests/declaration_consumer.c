#include <jutrans/jutrans.h>

#include <stddef.h>

int main(void)
{
    jutrans_result *result;

    result = jutrans_translate_request(NULL, 0);
    if (result == NULL) {
        return 2;
    }
    if (jutrans_result_get_status(result) !=
        JUTRANS_STATUS_INVALID_ARGUMENT) {
        jutrans_result_destroy(result);
        return 1;
    }
    if (jutrans_result_get_plan(result) != NULL) {
        jutrans_result_destroy(result);
        return 1;
    }
    jutrans_result_destroy(result);
    return 0;
}
