#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

#define TOMBSTONE (( void *) - 1)

void afficher_instructions(ParserResult *pr) {
    /* affiche les instructions de pr */

    printf("\nInstructions .DATA\n");

    for (int i = 0; i < pr->data_count; i++) {
        Instruction *instr = pr->data_instructions[i];
        printf("Instruction %d: %s %s", i+1, instr->mnemonic, instr->operand1);
        if (instr->operand2) {
            printf(", %s", instr->operand2);
        }
        printf("\n");
    }

    printf("\nInstructions .CODE\n");

    for (int i = 0; i < pr->code_count; i++) {
        Instruction *instr = pr->code_instructions[i];
        printf("Instruction %d: %s %s", i+1, instr->mnemonic, instr->operand1);
        if (instr->operand2) {
            printf(", %s", instr->operand2);
        }
        printf("\n");
    }
}

void afficher_labels(ParserResult *pr) {
    /* affiche les etiquettes de pr */
    printf("\nLabels\n");
    for (int i = 0; i < pr->labels->size; i++) {
        // Si entrée est valide (clé non NULL et non tombstone)
        if (pr->labels->table[i].key != NULL && pr->labels->table[i].key != TOMBSTONE) {
            char *label = pr->labels->table[i].key; // Récupère la clé (le label)
            int code_ligne = (int)(long)pr->labels->table[i].value; // Récupère la ligne associée au label
            printf("Label: %s -> Ligne: %d\n", label, code_ligne);
        }
    }
}

int main() {
    ParserResult* pr = parse("parser_exemple.txt"); 
    HashMap *memory_locations = hashmap_create();
    HashMap* label = hashmap_create(); 
    int adresse_courante = 0; 
    int code_count = 0; 
    char* l[] = {"START: MOV AX,BX","JMP NEXT", "NEXT: ADD AX,1", "HLT" };
    char* m[] = {"X DW 3", "y DB 4", "arr DB 5,6,7,8", "z DB 9"}; 

    printf("Test parser_data_instruction\n"); 
    for (int i = 0; i < 4; i++) {
        Instruction* t = parse_data_instruction(m[i], memory_locations, &adresse_courante);
        if (t) {
            printf("Mnemonic: %s, Operand1: %s, Operand2: %s\n", 
                t->mnemonic, 
                t->operand1, 
                t->operand2 ? t->operand2 : "NULL");
             }
        free_instruction(t);
    }
    
    printf("\nTest parser_code_instruction\n"); 
    for (int i = 0; i < 4; i++) {
        Instruction* c = parse_code_instruction(l[i], label, code_count); 
        if (c) {
            printf("Instruction %d:\n", i + 1);
            printf("  Mnemonic: %s\n", c->mnemonic);
            printf("  Operand1: %s\n", c->operand1 ? c->operand1 : "NULL");
            printf("  Operand2: %s\n", c->operand2 ? c->operand2 : "NULL");

        }
        code_count++; 
        free_instruction(c);
    } 

    printf("\n=== Contenu du HashMap labels ===\n");
    for (int i = 0; i < label->size; i++) {
        if (label->table[i].key != NULL) {
            printf("Key: %s, Value: %ld\n", label->table[i].key, (long)label->table[i].value);
        }
    }
    
    afficher_instructions(pr);
    afficher_labels(pr);

    //Liberation de la mémoire
    hashmap_destroy(label);
    hashmap_destroy(memory_locations);
    free_parser_PR(pr); 
    return 0;
}