#include "jvm.h"
#include "classfile.h"
#include "interp.h"


void do_the_thing(JVM *jvm, jr_string_view bytecode) {
    jvm->cf = (jvm_classfile) { 
        .allocator = make_allocator(arena, KiB(64)),
        .bytecode = bytecode 
    };
    jvm->interp = (jvm_interp) {
        .thread_count = 0,
        .interp_arena = make_allocator(arena, sizeof(jvm_thread) * MAX_THREAD_COUNT) 
    };
    jvm->native_method_handler = make_jvm_native_method_handler();
    native_method_append(&jvm->native_method_handler, 
                         SV_LITERAL("java/lang/JavaIO/printf/(Ljava/lang/String;)V"),
                         javaio_printf);
    parse_bytecode(&jvm->cf);
    interp_loop(jvm);
}
