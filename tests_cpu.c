#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

int main(){
    CPU *new = cpu_init(256);
    cpu_destroy(new);
    
    return 0;
}