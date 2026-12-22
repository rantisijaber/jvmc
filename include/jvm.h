#ifndef JVMC_H
#define JVMC_H

#include "classfile.h"
#include "interp.h"

typedef struct {
    jvm_class_file cf;
    jvm_interp interp; 
} JVM;

void do_the_thing(JVM* jvm);



#endif
