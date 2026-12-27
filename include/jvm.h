#ifndef JVMC_H
#define JVMC_H

#include "interp.h"
#include "jr_utils.h"

struct JVM {
    jvm_class_file cf;
    jvm_interp interp; 
};

void do_the_thing(JVM* jvm, jr_string_view bytecode);



#endif
