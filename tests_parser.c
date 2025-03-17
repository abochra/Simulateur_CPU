#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

int main(){
    HashMap *memory_locations = hashmap_create();
    int adresse_courante = 0;
    Instruction *instr1 = parse_data_instruction("X DW 3", memory_locations, &adresse_courante);
    Instruction *instr2 = parse_data_instruction("y DB 4", memory_locations, &adresse_courante);
    Instruction *instr3 = parse_data_instruction("arr DB 5,6,7,8", memory_locations, &adresse_courante);
    Instruction *instr4 = parse_data_instruction("z DB 9", memory_locations, &adresse_courante);
    
    printf("\n--- Contenu de memory_locations ---\n");
    for (int i = 0; i < memory_locations->size; i++) {
        //printf("i = %d\n", i);
        if ((memory_locations->table[i]).key != NULL) {  // Si une clé est présente
            int *value = (int *)((memory_locations->table[i]).value);
            printf("%s -> %d\n", (memory_locations->table[i]).key, *value);
        }
    }

    /*ParserResult *new_parse = parse ("parser_exemple.txt");
    free_parser_result(new_parse);
    */
    free_instruction(instr1);
    free_instruction(instr2);
    free_instruction(instr3);
    free_instruction(instr4);
    hashmap_destroy(memory_locations);
    return 0;
}