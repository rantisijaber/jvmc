#include "jr_utils.h"
#include <native-method.h>

//
// jvm_native_method_handler make_jvm_native_method_handler() {
//     jvm_native_method_handler handler = { .allocator = make_allocator(arena, KiB(16))};
//     handler.methods = handler.allocator.allocate(
//                     handler.allocator.internal_allocator,
//                     sizeof(native_method) * MAX_METHOD_COUNT);
//     handler.scanned_method_count = 0;
//     return handler;
// }


jvm_native_method_handler make_jvm_native_method_handler() {
    jvm_native_method_handler handler = { .allocator = make_allocator(arena, KiB(16))};
    handler.method_map = (method_sv_fmap) { 
        .buckets = handler.allocator.allocate(
                handler.allocator.internal_allocator,
                sizeof(method_sv_fmap_node) * MAX_METHOD_COUNT),
        .capacity = MAX_METHOD_COUNT,
        .size = 0
    };
    return handler;
}


void native_method_append(jvm_native_method_handler* handler, jr_string_view information, native_method function_pointer) {
    method_sv_fmap_put(&handler->method_map, information, function_pointer, &handler->allocator);
}
