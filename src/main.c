#include "jr_utils.h"
#include "classfile.h"
#include <stdio.h>
#include <stdlib.h>



#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L
#error "Needs to use C23"
#endif

int main(int argc, char** args) { 
    ERROR_CHECK(argc != 2, "Invalid number of arguments", return 1);

    const char* filename = args[1];

    auto file = fopen(filename, "rb");
    
    ERROR_CHECK(file == nullptr, "Could not open .class file",return 1);

    fseek(file, 0, SEEK_END);
    u64 size = ftell(file);
    rewind(file);

    auto temp = malloc(size);
    ERROR_CHECK(temp == nullptr, "Could not allocate mem", return 1);
    auto buffer = (u8 *) temp;
    
    
    usz bytes_read = fread(buffer, 1, size, file);
    if (bytes_read < size) return 1;

    fclose(file);

    jr_string_view sv = {
        .data = (const u8 *)buffer,
        .size = size
    };

    jvm_class_file cf = { .bytecode = sv };
    
    cf_parse_header(&cf);
    printf("0x%08X\n", cf.header.magic_number);

    return 0; 

}
