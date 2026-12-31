#include "jr_utils.h"
#include "interp.h"



constexpr usz MAX_METHOD_COUNT = 1'000;


typedef struct {
    slot_kind kind;
    svalue arg;
} native_svalue;


typedef native_svalue(*native_method)(usz arg_count, native_svalue* args);

GEN_SV_KEY_FMAP(method, native_method, MAX_METHOD_COUNT)

typedef struct {
    method_sv_fmap method_map;    
    jr_allocator allocator;
} jvm_native_method_handler;





jvm_native_method_handler make_jvm_native_method_handler();
void native_method_append(jvm_native_method_handler* handler, jr_string_view information, native_method function_pointer);
native_svalue javaio_printf(usz arg_count, native_svalue* args);
native_svalue class_get_name(usz arg_count, native_svalue* args);
native_svalue object_get_class(usz arg_count, native_svalue* args);
