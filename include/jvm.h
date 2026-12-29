#ifndef JVMC_H
#define JVMC_H

#include "interp.h"
#include "jr_utils.h"
#include "registry.h"

struct JVM {
    jvm_classfile cf;
    jvm_interp interp; 
    jvm_classfile_registry registry;
};

void do_the_thing(JVM* jvm, jr_string_view bytecode);



#endif
