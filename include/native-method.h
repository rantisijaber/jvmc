#include "jr_utils.h"
#include "interp.h"

constexpr usz MAX_METHOD_COUNT = 1'000;

typedef struct {
    slot_kind kind;
    svalue arg;
} native_svalue;


typedef native_svalue(*native_method)(usz arg_count, native_svalue* args);

typedef struct {
    usz scanned_method_count;
    native_method* methods;
    jr_allocator allocator;
} jvm_native_method_handler;


// native_method_handler make_native_method_handler();
// void native_method_append(native_method_handler* handler);
// native_svalue javaio_printf(usz arg_count, native_svalue* args);
// native_svalue class_get_name(usz arg_count, native_svalue* args);
// native_svalue object_get_class(usz arg_count, native_svalue* args);
