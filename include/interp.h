#ifndef JVM_INTERP_H 
#define JVM_INTERP_H 

#include "jr_utils.h"
#include "classfile.h"

constexpr usz MAX_FRAME_COUNT = 10'000;


typedef union {
    i32 integer_value;
    f32 float_value;
    i64 long_value;
    f64 double_value;
    void* reference_value;
} svalue;

typedef struct {
    svalue* opstack;
    svalue* locals;
    usz stack_pointer;
    usz program_counter;
    jvm_member* method;
} jvm_stack_frame;

typedef struct {
    usz frame_pointer;
    jvm_stack_frame* frames;
    jr_allocator thread_arena;
} jvm_thread;

typedef struct {
    jvm_thread* threads;
    usz thread_count;
} jvm_interp;

void interp_loop(jvm_class_file* cf);
jvm_thread make_thread(void);
void thread_destroy(jvm_thread* thread);
jvm_stack_frame make_frame(jvm_member* method,
                           jr_allocator* arena);
void exec_frame(jvm_stack_frame* frame);

void push_main(jvm_thread* thread, const jvm_class_file* cf);
void handle_push(const jvm_stack_frame* frame);
void handle_iload(const jvm_stack_frame* frame);
void handle_istore(const jvm_stack_frame* frame);
void handle_iadd(const jvm_stack_frame* frame);
void handle_invokestatic(const jvm_class_file* cf);
i32 handle_ireturn(const jvm_stack_frame* frame);


#endif 


