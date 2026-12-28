#ifndef JVM_INTERP_H 
#define JVM_INTERP_H 

#include "jr_utils.h"
#include "classfile.h"

constexpr usz MAX_FRAME_COUNT = 10'000;
constexpr usz MAX_PARAM_COUNT = 255;

typedef enum {
    iconst_n,
    bipush,
    sipush,
    ldc,
    iload,
    iload_n,
    istore,
    istore_n,
    iadd,
    invokestatic,
    ireturn,
    return_o,
    UNKOWN_OPCODE,
} opcode;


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
    usz frame_count;
    jvm_stack_frame* frames;
    jr_allocator thread_arena;
} jvm_thread;

typedef struct {
    jvm_thread* threads;
    usz thread_count;
} jvm_interp;


typedef enum {
    SLOT_BYTE,
    SLOT_CHAR,
    SLOT_SHORT,
    SLOT_INTEGER,
    SLOT_BOOLEAN,
    SLOT_LONG,
    SLOT_DOUBLE,
    SLOT_FLOAT,
    SLOT_OBJECT,
    SLOT_ARRAY,
    
    SLOT_VOID,
} slot_kind;

typedef struct {
    usz depth;
    slot_kind array_of_kind;
} array_j;

typedef struct {
    slot_kind kind; 
    union {
        array_j arr;
        jr_string_view load;
    } special_type_info;
} method_slot;

typedef struct {
    usz pos;
    method_slot return_s;
    method_slot parameters[MAX_PARAM_COUNT];
} method_signature_return;



void interp_loop(const jvm_class_file* cf);

void push_svalue(jvm_stack_frame* frame, svalue value);
svalue pop_svalue(jvm_stack_frame* frame);


jvm_thread make_thread(void);
void thread_destroy(jvm_thread* thread);
void push_main(jvm_thread* thread, const jvm_class_file* cf);

jvm_stack_frame make_frame(jvm_member* method, jr_allocator* arena);
void exec_frame(jvm_thread* thread, const jvm_class_file* cf);

void handle_return_o(jvm_thread* thread);
void handle_ldc(jvm_stack_frame* frame, const jvm_class_file* cf);
void handle_bipush(jvm_stack_frame* frame);
void handle_iconst(jvm_stack_frame* frame, u8 byte);
void handle_sipush(jvm_stack_frame* frame);
void handle_iload(jvm_stack_frame* frame);
void handle_iloadn(jvm_stack_frame* frame, u8 byte);
void handle_istore(jvm_stack_frame* frame);
void handle_istoren(jvm_stack_frame* frame, u8 byte);
void handle_iadd(jvm_stack_frame* frame);
void handle_isub(jvm_stack_frame* frame);
void handle_imul(jvm_stack_frame* frame);
void handle_idiv(jvm_stack_frame* frame);
void handle_irem(jvm_stack_frame* frame);
void handle_ineg(jvm_stack_frame* frame);
void handle_invokestatic(jvm_thread* thread, const jvm_class_file* cf);
void handle_ireturn(jvm_thread* thread);


void set_signature(method_signature_return* sig, jr_string_view desc); 

#endif 


