#ifndef JVM_CLASSFILE_H
#define JVM_CLASSFILE_H

#include "jr_utils.h"
#include "conpool.h"

typedef struct JVM JVM;
typedef struct jvm_header jvm_header;
typedef struct jvm_member jvm_member;
typedef struct jvm_class_file jvm_class_file;
typedef struct jvm_attribute jvm_attribute;
typedef union jvm_field jvm_field;
typedef union jvm_method jvm_method;

#define ALL_FLAGS(flags, masks) (((flags) & (masks))== (masks))

typedef enum {
    CLASS_PUBLIC     = 0x0001,
    CLASS_FINAL      = 0x0010,
    CLASS_SUPER      = 0x0020,
    CLASS_INTERFACE  = 0x0200,
    CLASS_ABSTRACT   = 0x0400,
    CLASS_SYNTHETIC  = 0x1000,
    CLASS_ANNOTATION = 0x2000,
    CLASS_ENUM       = 0x4000,
} class_flags;


typedef enum {
    FIELD_PUBLIC    = 0x0001,
    FIELD_PRIVATE   = 0x0002,
    FIELD_PROTECTED = 0x0004,
    FIELD_STATIC    = 0x0008,
    FIELD_FINAL     = 0x0010,
    FIELD_VOLATILE  = 0x0040,
    FIELD_TRANSIENT = 0x0080,
    FIELD_SYNTHETIC = 0x1000,
    FIELD_ENUM      = 0x4000,
} field_flags;

typedef enum {
    METHOD_PUBLIC       = 0x0001,
    METHOD_PRIVATE      = 0x0002,
    METHOD_PROTECTED    = 0x0004,
    METHOD_STATIC       = 0x0008,
    METHOD_FINAL        = 0x0010,
    METHOD_SYNCHRONIZED = 0x0020,
    METHOD_BRIDGE       = 0x0040,
    METHOD_VARARGS      = 0x0080,
    METHOD_NATIVE       = 0x0100,
    METHOD_ABSTRACT     = 0x0400,
    METHOD_STRICT       = 0x0800,
    METHOD_SYNTHETIC    = 0x1000,
} method_flags;

struct jvm_header {
    u32 magic_number;
    u16 minor;
    u16 major;
    u16 constant_pool_count;
};

struct jvm_attribute {
    u16 name_index;
    u32 length;
    jr_string_view info;
};


#define make_attribute(pos, name_index, length)                          \
   (jvm_attribute) {                                                     \
        .name_index = name_index,                                        \
        .length = length,                                                \
        .info = sv_substring(cf->bytecode, pos, name_index + length - 1) \
    }                                                                    \


typedef enum { METHOD, FIELD } member_kind;

typedef struct {
    u8 start_pc[2];
    u8 end_pc[2];
    u8 catch_type[2];
} exception_table;

typedef struct {
    u16 max_stack;
    u16 max_locals;
    u32 code_length;
    u8* code_bytes;
    u16 exception_table_length;
    exception_table* tables;
} code_attribute;


// typedef union {
//
//
// } specific_attribute;

struct jvm_member {
    member_kind kind;
    u16 m_access_flags;
    u16 name_index;
    u16 descriptor_info;
    u16 attribute_count;
    jvm_attribute* attributes;

    code_attribute code;
};


jvm_member make_member(jvm_class_file* cf);
u16 parse_m_acc_flags(jvm_class_file* cf); 


struct jvm_class_file {
    usz pos;
    jvm_header header;
    u16 this_class;
    u16 super_class;
    u16 interface_count;
    u16 field_count;
    u16 method_count;
    u16 cf_access_flags;
    u16 attribute_count;
    jvm_attribute* attributes;
    u16* interface_indices;
    jvm_member* fields;
    jvm_member* methods;
    jr_string_view bytecode;
    jvm_constant_pool pool;
    jr_allocator allocator;
};



u16 parse_u16(jvm_class_file* cf);
u32 parse_u32(jvm_class_file* cf);

void cf_parse_access_flags(jvm_class_file* cf);
void cf_init(jvm_class_file* cf, jr_string_view bytecode);
void parse_bytecode(JVM* jvm);
void cf_destroy(jvm_class_file* cf);



void cf_display(jvm_class_file* cf);


#endif

