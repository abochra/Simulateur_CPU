#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

int main() {
    // Initialisation du CPU avec une mémoire de 256 unités
    CPU *cpu = setup_test_environment();
    if (cpu == NULL) {
        printf("Échec de l'initialisation du CPU.\n");
        return 1;
    }
    cpu_destroy(cpu);
    return 0;
}
