#ifndef JVMC_REGISTRY_H
#define JVMC_REGISTRY_H

#include "classfile.h"
#include "jr_utils.h"


GEN_PAIR_OF(registry, jr_string_view, jvm_classfile*)

typedef struct registry_node {
    struct registry_node* next;
    registry_pair pair;
} registry_node;

typedef struct {
    registry_node** buckets;
    usz capacity;
    usz size;
} classfile_map;

typedef struct {
    classfile_map cf_map;
    jr_string_view load_from;
    jr_allocator allocator;
    jvm_classfile* loaded_classfiles;
    usz loaded_classfile_count;
} jvm_classfile_registry;


classfile_map make_cf_map(usz capacity, jr_allocator* allocator);
jvm_classfile* cf_map_get(classfile_map* map, jr_string_view key);
void cf_map_put(jvm_classfile_registry* registry, jr_string_view key, jvm_classfile* cf);
void registry_init(jvm_classfile_registry* registry, jr_string_view load_from, usz mem);
jvm_classfile load_classfile_from_disk(jr_string_view class, jvm_classfile_registry* registry);
void registry_destroy(jvm_classfile_registry* registry);


#endif
