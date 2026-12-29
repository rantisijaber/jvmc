#include "interp.h"
#include "classfile.h"
#include "conpool.h"
#include "jr_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include "jvm.h"

//
//
// static void parse_descriptor(jvm_constant_pool* pool, descriptor_info info) {
//
// }

static jvm_stack_frame* peek_current_frame(jvm_thread* thread) {
    if (thread->frame_count > 0) {
        return &thread->frames[thread->frame_count - 1];
    }

    WARN("Cannot peek, callstack empty", return nullptr);
}

static jvm_stack_frame* pop_current_frame(jvm_thread* thread) {
    if (thread->frame_count > 0) {
        return &thread->frames[--thread->frame_count];
    }

    WARN("Cannot pop, callstack empty", return nullptr);
}

static u8 get_next_byte(jvm_stack_frame* frame) {
    return frame->method->code.code_bytes[frame->program_counter++];
}

static opcode resolve_opcode(u8 opcode) {
    switch (opcode) {
        case 0x02: case 0x03: 
        case 0x04:case 0x05:
        case 0x06: case 0x07:
        case 0x08:
            return iconst_n;
        case 0x10:
            return bipush;
        case 0x11:
            return sipush;
        case 0x12:
            return ldc;
        case 0x15:
            return iload;
        case 0x1A: case 0x1B:
        case 0x1C: case 0x1D:
            return iload_n;
        case 0x36: 
            return istore;
        case 0x3B: case 0x3C:
        case 0x3D: case 0x3E:
            return istore_n;
        case 0x60:
            return iadd;
        case 0xB8:
            return invokestatic;
        case 0xAC:
            return ireturn;
        case 0xB1:
            return return_o; 
        default: ERROR_NCONDITION("Invalid opcode or not implemented yet", 
            exit(EXIT_FAILURE));
    }
            
}

void push_svalue(jvm_stack_frame* frame, svalue value) {
    frame->opstack[frame->stack_pointer++] = value;
}

svalue pop_svalue(jvm_stack_frame* frame) {
    return frame->opstack[--frame->stack_pointer];
}

void interp_loop(JVM* jvm) {
    jvm_interp* interp = &jvm->interp;
    interp->threads = interp->interp_arena.allocate(
                interp->interp_arena.internal_allocator, sizeof(jvm_thread));
    interp->threads[interp->thread_count++] = make_thread();
    jvm_thread* thread = &interp->threads[0];
    push_main(thread, &jvm->cf);
    while (thread->frame_count != 0) {
        exec_frame(thread, &jvm->cf);
    }

    thread_destroy(thread);
}

jvm_thread make_thread(void) {
    jvm_thread result = { .thread_arena = make_allocator(arena, MiB(1))};
    result.frame_count = 0;
    result.frames = result.thread_arena.allocate(result.thread_arena.internal_allocator,
                                                sizeof(jvm_stack_frame) * MAX_FRAME_COUNT);
    return result;
}

void thread_destroy(jvm_thread* thread) {
    thread->thread_arena.destroy(thread->thread_arena.internal_allocator);
    thread->frame_count = 0;
    thread->frames = nullptr;
}

jvm_stack_frame make_frame(jvm_member* method,
                           jr_allocator* arena) {
    svalue* values = arena->allocate(arena->internal_allocator, 
                    (method->code.max_locals
                    + method->code.max_stack)
                    * sizeof(svalue));
    jvm_stack_frame frame = {
        .method = method,
        .locals = values,
        .opstack = values + method->code.max_locals,
        .stack_pointer = 0,
        .program_counter = 0
    };

    return frame;
}

void push_main(jvm_thread* thread, const jvm_classfile* cf) {
    for (usz i = 0; i < cf->method_count; i++) {
        jvm_member curr_method = cf->methods[i];
        constant_pool_entry entry = cf->pool.entries[curr_method.name_index]; 
        if (ALL_FLAGS(curr_method.m_access_flags, METHOD_STATIC | METHOD_PUBLIC) 
            && entry.tag == TYPE_UTF8 
            && sv_equals(SV_LITERAL("main"), entry.val_utf8)
            && cf->pool.entries[curr_method.descriptor_info].tag == TYPE_UTF8
            && sv_equals(SV_LITERAL("([Ljava/lang/String;)V"), cf->pool.entries[curr_method.descriptor_info].val_utf8)) {
            
            thread->frames[thread->frame_count] = make_frame(&cf->methods[i], &thread->thread_arena); 
            thread->frames[thread->frame_count++].locals[0] = (svalue) { .reference_value = nullptr };
            return;
        }
    }

    ERROR_NCONDITION("Could not resolve main method",
                    exit(EXIT_FAILURE));
}


void exec_frame(jvm_thread* thread, const jvm_classfile* cf) {
    jvm_stack_frame* frame = peek_current_frame(thread); 
    usz code_length = frame->method->code.code_length;
    for (; frame->program_counter < code_length;) {
        u8 byte = get_next_byte(frame);
        switch (resolve_opcode(byte)) {
            case iconst_n: handle_iconst(frame, byte); break;
            case bipush: handle_bipush(frame); break;
            case ldc: handle_ldc(frame, cf); break;
            case sipush: handle_sipush(frame); break;
            case iload: handle_iload(frame); break;
            case iload_n: handle_iloadn(frame, byte); break; 
            case istore: handle_istore(frame); break;
            case istore_n: handle_istoren(frame, byte); break;
            case iadd: handle_iadd(frame); break;
            case ireturn: handle_ireturn(thread); return;
            case return_o: handle_return_o(thread); return;
            case invokestatic: handle_invokestatic(thread, cf); return;
            case UNKOWN_OPCODE: ERROR_NCONDITION("Unknown opcode", exit(EXIT_FAILURE));  
        }
    }
}


void handle_iconst(jvm_stack_frame* frame, u8 byte) {
    u32 result = byte;
    i32 value = result - 3;
    push_svalue(frame, (svalue) { .integer_value = value});
}
void handle_bipush(jvm_stack_frame* frame) {
    i8 signed_byte = (i8) get_next_byte(frame);
    i32 sign_extend = signed_byte;
    push_svalue(frame, (svalue) { .integer_value = sign_extend } );

}

// will have to handle class and methodtype and methodhandle
void handle_ldc(jvm_stack_frame* frame, const jvm_classfile* cf) {
    u8 value_pool_index = frame->method->code.code_bytes[frame->program_counter++];
    constant_pool_entry entry = cf->pool.entries[value_pool_index];
    svalue value = {0};
    switch (entry.tag) {
        case TYPE_UTF8:
            value.reference_value = &entry.val_utf8;
            break;    
    case TYPE_INTEGER:
            i32 signed_val = (i32) entry.val_32;
            value.integer_value = signed_val;
            break;
        case TYPE_FLOAT:
            f32 result = (f32) entry.val_32;
            value.float_value = result;
            break;
        default: ERROR_NCONDITION("Could not handle \"ldc\" opcode ", exit(EXIT_FAILURE)); 
    }

    push_svalue(frame, value); 
}

void handle_sipush(jvm_stack_frame* frame) {
    svalue value = {0};
    u8 fbyte = get_next_byte(frame);
    u8 sbyte = get_next_byte(frame);

    u16 unsigned_result = ((fbyte & 0xFFFF) << 8) |
                            (sbyte & 0xFFF);
    i16 signed_result = (i16) unsigned_result;
    
    value.integer_value = (i32) signed_result;
    push_svalue(frame, value);
}
void handle_iload(jvm_stack_frame* frame) {
    u8 index = get_next_byte(frame);
    push_svalue(frame, (svalue) { .integer_value = frame->locals[index].integer_value });
}

void handle_iloadn(jvm_stack_frame* frame, u8 byte) {
    u8 bottom_nibble = byte & 0xF;
    push_svalue(frame, (svalue) {
        .integer_value = frame->locals[bottom_nibble - 10].integer_value
    });
}
void handle_istore(jvm_stack_frame* frame) {
    svalue popped = pop_svalue(frame);
    u8 index = get_next_byte(frame);
    frame->locals[index] = popped;
}

void handle_istoren(jvm_stack_frame* frame, u8 byte) {
    svalue popped = pop_svalue(frame);
    u8 bottom_nibble = byte & 0xF;
    frame->locals[bottom_nibble - 11] = popped;
}

void handle_iadd(jvm_stack_frame* frame) {
    svalue sec = pop_svalue(frame);
    svalue first = pop_svalue(frame);

    push_svalue(frame, (svalue) {
        .integer_value = first.integer_value + sec.integer_value
    });

    printf("added value: %d\n", frame->opstack->integer_value);
}

void handle_isub(jvm_stack_frame* frame) {
    svalue sec = pop_svalue(frame);
    svalue first = pop_svalue(frame);

    push_svalue(frame, (svalue) {
        .integer_value = first.integer_value - sec.integer_value
    }); 
}

void handle_imul(jvm_stack_frame* frame) {
    svalue sec = pop_svalue(frame);
    svalue first = pop_svalue(frame);

    push_svalue(frame, (svalue) {
        .integer_value = first.integer_value * sec.integer_value
    }); 
}
void handle_idiv(jvm_stack_frame* frame) {
    svalue sec = pop_svalue(frame);
    svalue first = pop_svalue(frame);

    push_svalue(frame, (svalue) {
        .integer_value = first.integer_value / sec.integer_value
    }); 
}
void handle_irem(jvm_stack_frame* frame) {
    svalue sec = pop_svalue(frame);
    svalue first = pop_svalue(frame);

    push_svalue(frame, (svalue) {
        .integer_value = first.integer_value %  sec.integer_value
    }); 
}

void handle_ineg(jvm_stack_frame* frame) {
    push_svalue(frame, (svalue) {
        .integer_value = pop_svalue(frame)  .integer_value * -1
    });
}

void handle_invokestatic(jvm_thread* thread, const jvm_classfile* cf) {
    jvm_stack_frame* frame = peek_current_frame(thread);
    u8 fbyte = get_next_byte(frame);
    u8 sbyte = get_next_byte(frame);

    u16 index = ((fbyte & 0xFFFF) << 8) |
                            (sbyte & 0xFFF);
    constant_pool_entry ref = cf->pool.entries[index].tag == TYPE_METHODREF ?
                cf->pool.entries[index]: (constant_pool_entry) { .tag = TYPE_NONEXIST };
    ERROR_CHECK(ref.tag == TYPE_NONEXIST,
                "Invalid index, could not find method reference for invokestatic", exit(EXIT_FAILURE));
    u16 name_and_type_index = ref.val_32 & 0xFFFF;
    constant_pool_entry name_and_type = cf->pool.entries[name_and_type_index];
    
    u16 name_index = name_and_type.val_32 >> 16; 
    jr_string_view name= cf->pool.entries[name_index].tag == TYPE_UTF8 ? 
                cf->pool.entries[name_index].val_utf8 : (jr_string_view) {.size = 0};
    ERROR_CHECK(name.size == 0, "Could not resolve class name when calling invokestatic", exit(EXIT_FAILURE));

    u16 desc_index = name_and_type.val_32 & 0xFFFF;
    ERROR_CHECK(cf->pool.entries[desc_index].tag != TYPE_UTF8,
                "Invalid index, could not locate method desc.", exit(EXIT_FAILURE));
    
    jr_string_view desc = cf->pool.entries[desc_index].val_utf8;
    jvm_member* method_called = nullptr;
    for (usz i = 0; i < cf->method_count; i++) {
        if (sv_equals(desc,
            cf->pool.entries[cf->methods[i].descriptor_info].val_utf8) 
            && sv_equals(name, cf->pool.entries[cf->methods[i].name_index].val_utf8)) {
            method_called = &cf->methods[i];
        }
    }
    ERROR_CHECK(method_called == nullptr, "Could not find called method", exit(EXIT_FAILURE));
    method_signature_return sig = {0};
    set_signature(&sig, desc);
    thread->frames[thread->frame_count++] = make_frame(method_called, &thread->thread_arena);
    for (usz i = 0; i < sig.pos; i++) {
        svalue sv = pop_svalue(frame);
        peek_current_frame(thread)->locals[sig.pos - 1 - i] = sv;
    }

}

void set_signature(method_signature_return* sig, jr_string_view desc) {
    usz i = 1;

    for (; desc.data[i] != ')' && i < desc.size; i++) {
        switch (desc.data[i]) {
            case 'I': { if (sig->pos <= 255) sig->parameters[sig->pos++].kind = SLOT_INTEGER; break;}  
            case 'D': { 
                if (sig->pos <= 254) sig->parameters[sig->pos].kind = SLOT_DOUBLE;
                sig->pos += 2;
                break;
            }
            case 'B': { if (sig->pos <= 255) sig->parameters[sig->pos++].kind = SLOT_BYTE; break; }
            case 'C': { if (sig->pos <= 255) sig->parameters[sig->pos++].kind = SLOT_CHAR; break; }
            case 'S': { if (sig->pos <= 255) sig->parameters[sig->pos++].kind = SLOT_SHORT; break; }
            case 'Z': { if (sig->pos <= 255) sig->parameters[sig->pos++].kind = SLOT_BOOLEAN; break; }
            case 'F': { if (sig->pos <= 255) sig->parameters[sig->pos++].kind = SLOT_FLOAT; break; }
            case 'J': {
                if (sig->pos <= 254) sig->parameters[sig->pos].kind = SLOT_LONG;
                sig->pos += 2;
                break;
            }
            case 'L': {
                if (sig->pos <= 255) {
                    sig->parameters[sig->pos].kind = SLOT_OBJECT;
                    sig->parameters[sig->pos].special_type_info.load.data = desc.data + ++i;
                    while (i < desc.size 
                        && desc.data[i] != ')' && desc.data[i++] != ';') {
                        sig->parameters[sig->pos].special_type_info.load.size++; 
                    }
                    sig->pos++;
                }
                break;
            }
        }
        
    }
    for (; i < desc.size; i++) {
        switch (desc.data[i]) {
            case 'I': { sig->return_s.kind = SLOT_INTEGER; break; }  
            case 'D': { sig->return_s.kind = SLOT_DOUBLE; break; }
            case 'B': { sig->return_s.kind = SLOT_BYTE; break; }
            case 'C': { sig->return_s.kind = SLOT_CHAR; break; }
            case 'S': { sig->return_s.kind = SLOT_SHORT; break; }
            case 'Z': {  sig->return_s.kind = SLOT_BOOLEAN; break;  }
            case 'F': {  sig->return_s.kind = SLOT_FLOAT; break; } 
            case 'J': {  sig->return_s.kind = SLOT_LONG; break; }
            case 'L': {
                sig->return_s.kind = SLOT_OBJECT;
                sig->return_s.special_type_info.load.data = desc.data + ++i;
                while (i < desc.size) {
                    sig->return_s.special_type_info.load.size++;
                }
                break;
            }
        }
    }
}

void handle_ireturn(jvm_thread* thread) {
    jvm_stack_frame* curr_frame = pop_current_frame(thread);
    svalue return_value = pop_svalue(curr_frame);
    push_svalue(peek_current_frame(thread), return_value);

}

void handle_return_o(jvm_thread* thread) {
    pop_current_frame(thread);
}
