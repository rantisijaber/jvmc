#include "interp.h"
#include "classfile.h"
#include "conpool.h"
#include <stdlib.h>


void interp_loop(jvm_class_file* cf) {
    jvm_thread thread = make_thread();
    push_main(&thread, cf);
    while (thread.frame_pointer != 0) {}
}

jvm_thread make_thread(void) {
    jvm_thread result = { .thread_arena = make_allocator(arena, MiB(1))};
    result.frame_pointer = 0;
    result.frames = result.thread_arena.allocate(result.thread_arena.internal_allocator,
                                                sizeof(jvm_stack_frame) * MAX_FRAME_COUNT);
    return result;
}

void thread_destroy(jvm_thread* thread) {
    thread->thread_arena.destroy(thread->thread_arena.internal_allocator);
    thread->frame_pointer = 0;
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
            return;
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
