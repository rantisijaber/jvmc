#include "registry.h"
#include "classfile.h"
#include "jr_utils.h"

classfile_map make_cf_map(usz capacity, jr_allocator* allocator) {
     return (classfile_map) {
        .capacity = capacity,
        .size = 0,
        .buckets = allocator->allocate(allocator->internal_allocator,
                                       sizeof(registry_node*) * capacity)
    }; 
}

jvm_classfile* cf_map_get(classfile_map* map, jr_string_view key) {
    WARNING_CHECK(map->capacity == 0, "Empty map, cannot get", return nullptr);
    usz bucket_index = hash(key) % map->capacity;
    registry_node* bucket = map->buckets[bucket_index];
    for (; bucket != nullptr; bucket = bucket->next) {
        if (sv_equals(key, bucket->pair.key)) {
            return bucket->pair.value;
        } 
    }
    WARN("Could not find / load classfile", return nullptr);
}

void cf_map_put(jvm_classfile_registry* registry, jr_string_view key, jvm_classfile* cf) {

    WARNING_CHECK(registry->cf_map.capacity == 0, "Empty map, cannot get", return);
    classfile_map* map = &registry->cf_map;
    usz bucket_index = hash(key) % map->capacity;
    registry_node** bucket = &map->buckets[bucket_index];
    for(; *bucket != nullptr; bucket = &(*bucket)->next) {
        if (sv_equals(key, (*bucket)->pair.key)) return;
    }
   
    registry_node* appended_node = registry->allocator.allocate( 
                                registry->allocator.internal_allocator, sizeof(registry_node)); 
    WARNING_CHECK(appended_node == nullptr, "Could not allocate new node"
                    , return);
    appended_node->next = nullptr;
    appended_node->pair = (registry_pair) { .key = key, .value = cf};
    *bucket = appended_node;

    map->size++;
}

void registry_init(jvm_classfile_registry* registry, jr_string_view load_from, usz mem) {
    registry->load_from = load_from;
    registry->allocator = make_allocator(arena, mem);
    registry->cf_map = make_cf_map(DEFAULT_FIXED_MAP_SIZE, &registry->allocator);
}

void registry_destroy(jvm_classfile_registry* registry) {
    registry->allocator.destroy(registry->allocator.internal_allocator);
}
