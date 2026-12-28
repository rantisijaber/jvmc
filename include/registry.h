#ifndef JVMC_REGISTRY_H
#define JVMC_REGISTRY_H

#include "classfile.h"
#include "jr_utils.h"

GEN_FMAP_OF(classfile, jr_string_view, jvm_class_file)

typedef struct {
    jr_map classfile_map;
    jr_string_view load_from;
} jvm_classfile_registry;







#endif
