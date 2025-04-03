#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

int main(){
    CPU *new = cpu_init(256);
    create_segment(new->memory_handler, "test", 200, 100);
    int valeur = 37;
    store(new->memory_handler, "code", 50, &valeur);
    
    load(new->memory_handler, "code", 50);

    cpu_destroy(new);
    return 0;
}