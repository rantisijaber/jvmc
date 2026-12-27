#include "jvm.h"
#include "classfile.h"
#include "interp.h"


void do_the_thing(JVM *jvm, jr_string_view bytecode) {
    jvm->cf = (jvm_class_file) { 
        .allocator = make_allocator(arena, GiB(1)),
        .bytecode = bytecode 
    };
    parse_bytecode(jvm);
    interp_loop(&jvm->cf);
}
