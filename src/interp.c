#include "interp.h"
#include "classfile.h"
#include "conpool.h"
#include "jr_utils.h"
#include <stdlib.h>


jvm_thread make_thread(void) {
    return (jvm_thread) {
        .frame_pointer = 0,
        .frames = OS_ALLOC(MAX_FRAME_COUNT * sizeof(jvm_stack_frame)),
        .thread_arena = make_allocator(arena, MiB(1))
    };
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

void push_main(jvm_thread* thread, const jvm_class_file* cf) {
    for (usz i = 0; i < cf->method_count; i++) {
        jvm_member curr_method = cf->methods[i];
        constant_pool_entry entry = cf->pool.entries[curr_method.name_index]; 
        if (ALL_FLAGS(curr_method.m_access_flags, METHOD_STATIC | METHOD_PUBLIC) 
            && entry.tag == TYPE_UTF8 
            && sv_equals(SV_LITERAL("main"), entry.val_utf8)
            && cf->pool.entries[curr_method.descriptor_info].tag == TYPE_UTF8
            && sv_equals(SV_LITERAL("([Ljava/lang/String;)V"), cf->pool.entries[curr_method.descriptor_info].val_utf8)) {
            
            thread->frames[thread->frame_pointer++] = make_frame(&curr_method, &thread->thread_arena); 
        }
    }
    ERROR_NCONDITION("Could not resolve main method",
                    exit(EXIT_FAILURE));
}
void exec_frame(jvm_stack_frame* frame) {
    usz code_length = frame->method->code.code_length;
    for (usz i = 0; i < code_length; i++) {
        
    }
}



void handle_push(const jvm_stack_frame* frame);
void handle_iload(const jvm_stack_frame* frame);
void handle_istore(const jvm_stack_frame* frame);
void handle_iadd(const jvm_stack_frame* frame);
void handle_invokestatic(const jvm_class_file* cf) {
    
}
i32 handle_ireturn(const jvm_stack_frame* frame);
