#include "jr_utils.h"
#include <native-method.h>


jvm_native_method_handler make_jvm_native_method_handler() {
    jvm_native_method_handler handler = { .allocator = make_allocator(arena, KiB(16))};
    handler.methods = handler.allocator.allocate(
                    handler.allocator.internal_allocator,
                    sizeof(native_method) * MAX_METHOD_COUNT);
    handler.scanned_method_count = 0;
    return handler;
}

// void native_method_append(jvm_native_method_handler* handler);
