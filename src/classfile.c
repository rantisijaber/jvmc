#include "classfile.h"
#include "conpool.h"
#include "jr_utils.h"
#include "jvm.h"
#include <stdlib.h>
#include <stdio.h>

void cf_parse_access_flags(jvm_class_file* cf);
void cf_parse_header(jvm_class_file* cf);
void cf_parse_this_super(jvm_class_file* cf);
void cf_parse_interfaces(jvm_class_file* cf);
void cf_parse_fields(jvm_class_file* cf);
void cf_parse_methods(jvm_class_file* cf);
void cf_parse_conpool(jvm_class_file* cf);
void cf_parse_attributes(jvm_class_file* cf);


void parse_bytecode(JVM* jvm) {
    jvm_class_file* cf = &jvm->cf;
    cf_parse_header(cf);
// add error check
    void* temp = cf->allocator.allocate(cf->allocator.internal_allocator, sizeof(constant_pool_entry) 
                                    * cf->header.constant_pool_count + 1);
    ERROR_CHECK(temp == nullptr,"Could not alloc memory", exit(EXIT_FAILURE));
    cf->pool = (jvm_constant_pool) {
        .entries = (constant_pool_entry*) temp,
        .pos = 1
    };
    cf->pool.entries[0].tag = TYPE_IND0;
    cf_parse_conpool(cf);
    cf_parse_access_flags(cf);
    cf_parse_this_super(cf);
    cf_parse_interfaces(cf);
    cf_parse_fields(cf);

    // methods next

    cf_parse_methods(cf);
    cf_parse_attributes(cf);    


}


u16 parse_u16(jvm_class_file* cf) {
    u16 result = ((cf->bytecode.data[cf->pos] & 0xFFFF) << 8)
                | (cf->bytecode.data[cf->pos + 1] & 0xFFFF);
    cf->pos += 2;
    return result;
}

u32 parse_u32(jvm_class_file* cf) {
    return ((parse_u16(cf) & 0xFFFFFFF) << 16)
            | (parse_u16(cf) & 0xFFFFFFFF);
}




void cf_parse_header(jvm_class_file* cf) {
    cf->header.magic_number = parse_u32(cf);
    ERROR_CHECK(cf->header.magic_number != 0xCAFEBABE, "Invalid magic number", exit(EXIT_FAILURE));
    cf->header.minor = parse_u16(cf);
    cf->header.major = parse_u16(cf);
    cf->header.constant_pool_count = parse_u16(cf);
}

void cf_parse_this_super(jvm_class_file* cf) {
    u16 this_class = parse_u16(cf);
    ERROR_CHECK(cf->pool.entries[this_class].tag != TYPE_CLASS, 
            "Invalid this_class tag", exit(EXIT_FAILURE));
    u16 super_class = parse_u16(cf);
    if (super_class == 0 || ((cf->cf_access_flags >> 9) & 1)) {
        usz class_name_index = cf->pool.entries[super_class].val_16;
        jr_string_view class_name = 
                    cf->pool.entries[class_name_index].val_utf8;
        ERROR_CHECK(!sv_equals(class_name, SV_LITERAL("java/lang/Object")),
            "Object class not marked as super", exit(EXIT_FAILURE));
        }
    cf->this_class = this_class;
    cf->super_class = super_class;
}


void cf_parse_interfaces(jvm_class_file* cf) {
    u16 interface_count = parse_u16(cf);
    u16* interface_indices = (u16 *)cf->allocator.allocate(cf->allocator.internal_allocator, (sizeof(u16) * interface_count));
    for (usz i = 0; i < interface_count; i++) {
        interface_indices[i] = parse_u16(cf);
        ERROR_CHECK(cf->pool.entries[interface_indices[i]].tag != TYPE_CLASS,
                    "Interface pool entry not marked as a type_class", 
                    exit(EXIT_FAILURE));
    }
    cf->interface_count = interface_count;
    cf->interface_indices = interface_indices;

}

bool check_field_flags(u16 flags, jvm_class_file* cf) {
    if ((flags & FIELD_PUBLIC) || (flags & FIELD_PRIVATE)
        || (flags & FIELD_PROTECTED)) {
            if (!((flags & FIELD_PUBLIC) ^ (flags & FIELD_PROTECTED) ^ (flags & FIELD_PRIVATE)) 
                    || ALL_FLAGS(flags, FIELD_PUBLIC | FIELD_PRIVATE | FIELD_PROTECTED)) {
                return false;
            }
    }
    
    if (cf->cf_access_flags & CLASS_INTERFACE) {
        if (!(ALL_FLAGS(flags, FIELD_PUBLIC 
            | FIELD_STATIC | FIELD_FINAL))) {
            return false;
        }
    }
    
    return true;
}

// bool check_field_flags(u16 flags, jvm_class_file* cf) {
//     if ((flags & 1) || ((flags >> 1) & 1)
//         || (flags >> 2) & 1) {
//             if (!((flags & 1) ^ ((flags >> 1) & 1)
//                 ^ ((flags >> 2) & 1)) 
//             || ((flags & 1) && ((flags >> 1) & 1)
//             && ((flags >> 2) & 1))) return false;
//         }
//     if ((cf->cf_access_flags >> 9) & 1) {
//         if (!((flags & 1) && ((flags >> 3) & 1)
//             && ((flags >> 4) & 1))) return false;
//         if (((flags >> 1) & 1) || ((flags >> 2) & 1)
//             || ((flags >> 6) & 1) || ((flags >> 7) & 1)
//             || ((flags >> 14) & 1)) return false;
//     }
//
//     return true;    
// }
//
//
jvm_member make_field(jvm_class_file *cf){
    jvm_member member = {0};
    member.m_access_flags = parse_u16(cf);
    ERROR_CHECK(!check_field_flags(member.m_access_flags, cf),
                "Invalid field access flags", exit(EXIT_FAILURE));
    member.name_index = parse_u16(cf);
    ERROR_CHECK(cf->pool.entries[member.name_index].tag
                != TYPE_UTF8, "Invalid field name index",
                exit(EXIT_FAILURE));
    member.descriptor_info = parse_u16(cf);
    ERROR_CHECK(cf->pool.entries[member.descriptor_info].tag
                != TYPE_UTF8, "Invalid field descriptor count",
                exit(EXIT_FAILURE));
    member.attribute_count = parse_u16(cf);
    void* temp = cf->allocator.allocate(cf->allocator.internal_allocator,
            sizeof(jvm_attribute) * member.attribute_count);
    ERROR_CHECK(temp == nullptr, "Could not allocate mem", exit(EXIT_FAILURE));

    member.attributes = (jvm_attribute *) temp;
    for (usz i = 0; i < member.attribute_count; i++) {
        u16 name_index = parse_u16(cf);
        u32 length = parse_u32(cf);
        member.attributes[i] = make_attribute(cf->pos, name_index, length);     
        cf->pos += length;
    }
    // attribute stuff
    return member;    
}



void cf_parse_fields(jvm_class_file* cf) {
    cf->field_count = parse_u16(cf);
    void* temp = cf->allocator.allocate(cf->allocator.internal_allocator, sizeof(jvm_member) * cf->field_count);
    ERROR_CHECK(temp == nullptr, "Could not alloc memory", exit(EXIT_FAILURE));
    cf->fields = temp; 
    for (usz i = 0; i < cf->field_count; i++) {
        cf->fields[i] = make_field(cf); 
    }


}


void conpool_append(jvm_constant_pool* conpool, constant_pool_entry entry) {
    conpool->entries[conpool->pos++] = entry;
}



void cf_parse_conpool(jvm_class_file* cf) {
   for (usz i = 1; i < cf->header.constant_pool_count; i++) {
        u8 tag = cf->bytecode.data[cf->pos++];
        ConstantType entag = get_type(tag);
        constant_pool_entry entry = { .tag = entag };
        bool is64 = false;
        switch (entag) {
            case TYPE_UTF8: {
                u16 length = parse_u16(cf);
                jr_string_view parsed_utf8 = 
                    sv_substring(cf->bytecode, cf->pos, cf->pos + length - 1);  
                cf->pos += length;
                entry.val_utf8 = parsed_utf8;
                break;
            }
            case TYPE_DYNAMIC:
            case TYPE_INVOKEDYNAMIC:
            case TYPE_FIELDREF:
            case TYPE_METHODREF:
            case TYPE_INTERFACE_METHODREF:
            case TYPE_NAMEANDTYPE:
            case TYPE_INTEGER:
            case TYPE_FLOAT: {
                u32 parsed_32 = parse_u32(cf);
                entry.val_32 = parsed_32;
                break;
            }
            case TYPE_LONG:
            case TYPE_DOUBLE: {
                u32 top_bytes = parse_u32(cf);
                u32 bottom_bytes = parse_u32(cf);
                u64 parsed_64 = ((top_bytes & 0xFFFFFFFFFFFFFFFF) << 32) 
                                | ((bottom_bytes & 0xFFFFFFFFFFFFFFFF));
                entry.val_64 = parsed_64;
                i++;
                is64 = true;
                break;
            }
            case TYPE_CLASS:
            case TYPE_STRING:
            case TYPE_METHODTYPE:
            case TYPE_MODUL:
            case TYPE_PACKAGE: {
                u16 parsed_16 = parse_u16(cf);
                entry.val_16 = parsed_16;
                break;
            }
            case TYPE_METHODHANDLE: {
                jvm_method_handle handle = {0};
                handle.kind = cf->bytecode.data[cf->pos++];
                handle.index = parse_u16(cf);
                entry.method_handle = handle;
                break;
            }
            default:
                ERROR_NCONDITION("Invalid tag", exit(EXIT_FAILURE));    

                
        } 
        conpool_append(&cf->pool, entry);
        if (is64) {
            conpool_append(&cf->pool, 
                (constant_pool_entry){ .tag = TYPE_AFTER64 });
        }

    } 
}

bool check_method_flags(u16 flags, jvm_class_file* cf) {
    if ((flags & 1) || ((flags >> 1) & 1)
        || ((flags >> 2) & 1)) {
            if (!((flags & 1) ^ ((flags >> 1) & 1)
                ^ ((flags >> 2) & 1)) 
            || ((flags & 1) && ((flags >> 1) & 1)
            && ((flags >> 2) & 1))) return false;
        }
    if (cf->header.major < 52 && !((flags & 1) || (flags >> 1) & 1)) return false;

    if ((cf->cf_access_flags >> 9) & 1) {
       if (((flags >> 2) & 1) || ((flags >> 4) & 1)
            || ((flags >> 5) & 1) || ((flags >> 8) & 1)) return false;
        
    }

    if ((cf->cf_access_flags >> 10) & 1) {
      if (((flags >> 1) & 1) || ((flags >> 3) & 1)
            || ((flags >> 4) & 1) || ((flags >> 5) & 1)
            || ((flags >> 8) & 1)) return false;
    }
    return true;
}

jvm_member make_method(jvm_class_file *cf){
    jvm_member member = {.kind = METHOD};
    member.m_access_flags = parse_u16(cf);
    ERROR_CHECK(!check_method_flags(member.m_access_flags, cf),
                "Invalid method access flags", exit(EXIT_FAILURE));
    member.name_index = parse_u16(cf);
    ERROR_CHECK(cf->pool.entries[member.name_index].tag
                != TYPE_UTF8, "Invalid method name index",
                exit(EXIT_FAILURE));
    member.descriptor_info = parse_u16(cf);
    ERROR_CHECK(cf->pool.entries[member.descriptor_info].tag
                != TYPE_UTF8, "Invalid method descriptor info",
                exit(EXIT_FAILURE));
    member.attribute_count = parse_u16(cf);
    void* temp = cf->allocator.allocate(cf->allocator.internal_allocator, sizeof(jvm_attribute) * member.attribute_count);
    ERROR_CHECK(temp == nullptr, "Could not allocate mem", exit(EXIT_FAILURE));

    member.attributes = (jvm_attribute *) temp;
    for (usz i = 0; i < member.attribute_count; i++) {
        u16 name_index = parse_u16(cf);
        u32 length = parse_u32(cf);
            
        
        usz prev_pos = cf->pos;
             
        if (sv_equals(cf->pool.entries[name_index].val_utf8, SV_LITERAL("Code"))){
            
            member.code.max_stack = parse_u16(cf);
            member.code.max_locals = parse_u16(cf);
            member.code.code_length = parse_u32(cf);
            
            void* temp = cf->allocator.allocate(cf->allocator.internal_allocator, member.code.code_length);
            ERROR_CHECK(temp == nullptr, "Could not alloc mem", exit(EXIT_FAILURE));
            member.code.code_bytes = temp;

            for (usz i = 0; i < member.code.code_length; i++) {
                member.code.code_bytes[i] = cf->bytecode.data[cf->pos++];
            }
        }
        cf->pos = prev_pos + length; 
    member.attributes[i] = make_attribute(prev_pos, name_index, length);

    }

    return member;    
}

void cf_parse_methods(jvm_class_file *cf) {
    cf->method_count = parse_u16(cf);

    void* temp = cf->allocator.allocate(cf->allocator.internal_allocator, sizeof(jvm_member) * cf->method_count);
    ERROR_CHECK(temp == nullptr, "Could not alloc memory", exit(EXIT_FAILURE));
    cf->methods = temp;

    for (usz i = 0; i < cf->method_count; i++) {
        cf->methods[i] = make_method(cf);
    }

}


void cf_parse_attributes(jvm_class_file* cf) {
    cf->attribute_count = parse_u16(cf);

    void* temp = cf->allocator.allocate(cf->allocator.internal_allocator, sizeof(jvm_attribute) * cf->attribute_count);

    ERROR_CHECK(temp == nullptr, "Could not allocate memory", exit(EXIT_FAILURE));

    cf->attributes = temp;
    for (usz i = 0; i < cf->attribute_count; i++) {
        u16 name_index = parse_u16(cf);
        u32 length = parse_u32(cf);
        cf->attributes[i] = make_attribute(cf->pos, name_index, length);
        
        cf->pos += length;
    }
}

void cf_parse_access_flags(jvm_class_file* cf){
    u16 flags = parse_u16(cf);
    if (flags & CLASS_INTERFACE) {
        ERROR_CHECK(!(flags & CLASS_ABSTRACT), 
            "Invalid class access flags", exit(EXIT_FAILURE)); 
        ERROR_CHECK((flags & (CLASS_ENUM | CLASS_FINAL | CLASS_SUPER)),
            "Invalid class access flags", exit(EXIT_FAILURE));
    } else {
        ERROR_CHECK((flags & CLASS_ANNOTATION),
            "Invalid class access flags", exit(EXIT_FAILURE));
        ERROR_CHECK(((flags & CLASS_FINAL) && (flags & CLASS_ABSTRACT)),
            "Invalid class access flags", exit(EXIT_FAILURE));
    }
    
    cf->cf_access_flags = flags;
}

ConstantType get_type(u8 tag) {
    switch (tag) {
        case 1: return TYPE_UTF8;
        case 3: return TYPE_INTEGER;
        case 4: return TYPE_FLOAT;
        case 5: return TYPE_LONG;
        case 6: return TYPE_DOUBLE;
        case 7: return TYPE_CLASS;
        case 8: return TYPE_STRING;
        case 9: return TYPE_FIELDREF;
        case 10: return TYPE_METHODREF;
        case 11: return TYPE_INTERFACE_METHODREF;
        case 12: return TYPE_NAMEANDTYPE;
        case 15: return TYPE_METHODHANDLE;
        case 16: return TYPE_METHODTYPE;
        case 17: return TYPE_DYNAMIC;
        case 18: return TYPE_INVOKEDYNAMIC;
        case 19: return TYPE_MODUL;
        case 20: return TYPE_PACKAGE;
        default: return TYPE_NONEXIST;
    }
}
