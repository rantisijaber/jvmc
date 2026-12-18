#include "interp.h"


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
        .stack_pointer = 0
    };
// handle interp stuff here

    return frame;
}


void handle_push(const jvm_stack_frame* frame);
void handle_iload(const jvm_stack_frame* frame);
void handle_istore(const jvm_stack_frame* frame);
void handle_iadd(const jvm_stack_frame* frame);
void handle_invokestatic(const jvm_class_file* cf);
i32 handle_ireturn(const jvm_stack_frame* frame);
