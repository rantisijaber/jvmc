#ifndef JVMC_H
#define JVMC_H

#include "interp.h"
#include "jr_utils.h"
#include "registry.h"
#include "native-method.h"

struct JVM {
    jvm_classfile cf;
    jvm_interp interp; 
    jvm_classfile_registry registry;
    jvm_native_method_handler native_method_handler;
};

void do_the_thing(JVM* jvm, jr_string_view bytecode);



#endif
