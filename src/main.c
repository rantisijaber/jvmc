#include <stdio.h>
#include <stdlib.h>
#include "jvm.h"


#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L
    #error "use modern C buddy"
#endif

int main(int argc, char** args) { 

    ERROR_CHECK(argc != 2, "Invalid number of arguments", return 1);

    const char* filename = args[1];

    void* file = fopen(filename, "rb");
    
    ERROR_CHECK(file == nullptr, "Could not open .class file",return 1);

    fseek(file, 0, SEEK_END);
    u64 size = ftell(file);
    rewind(file);

    void* temp = malloc(size);
    ERROR_CHECK(temp == nullptr, "Could not allocate mem", return 1);
    u8* buffer = (u8 *) temp;
    
    
    usz bytes_read = fread(buffer, 1, size, file);
    if (bytes_read < size) return 1;

    fclose(file);

    jr_string_view sv = {
        .data = (const u8 *)buffer,
        .size = size
    };
    
    
    JVM jvm = {
        .cf = {
            .allocator = make_allocator(arena, GiB(1)), //testing only
            .bytecode = sv
        }
    };
    
    parse_bytecode(&jvm);

    return 0; 

}
