#include "registry.h"
#include "classfile.h"
#include "jr_utils.h"
#include <stdlib.h>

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
    registry->cf_map = make_cf_map(DEFAULT_FIXED_MAP_SIZE,&registry->allocator);
    registry->loaded_classfiles = registry->allocator.allocate(
                    registry->allocator.internal_allocator,
                    DEFAULT_FIXED_MAP_SIZE * sizeof(jvm_classfile));
}


jvm_classfile load_classfile_from_disk(jr_string_view class, jvm_classfile_registry* registry) {
   
    u8* buffer = nullptr;
    memcpy(buffer, registry->load_from.data, registry->load_from.size);
    memcpy(buffer, class.data + registry->load_from.size, class.size);
    
    ERROR_CHECK(buffer == nullptr, "Could not load class", exit(EXIT_FAILURE));

    FILE* file = fopen((const char*)buffer, "rb");
    
    ERROR_CHECK(file == nullptr, "Could not open .class file", exit(EXIT_FAILURE));

    fseek(file, 0, SEEK_END);
    u64 size = ftell(file);
    rewind(file);

    u8* data = registry->allocator.allocate(registry->allocator.internal_allocator, size);
    
    
    usz bytes_read = fread(data, 1, size, file);
    ERROR_CHECK(bytes_read < size, "Could not read entire classfile", exit(EXIT_FAILURE));
    fclose(file);

    jr_string_view classfile_as_sv = {
        .data = data,
        .size = size
    };
    
    jvm_classfile* cf = &registry->loaded_classfiles[registry->loaded_classfile_count];
    cf->bytecode = classfile_as_sv;
    cf->allocator = make_allocator(arena, sizeof(jvm_classfile) * 2);
    parse_bytecode(cf);
    cf_map_put(registry, class, cf);
    return registry->loaded_classfiles[registry->loaded_classfile_count++];
}

void registry_destroy(jvm_classfile_registry* registry) {
    registry->allocator.destroy(registry->allocator.internal_allocator);
}

