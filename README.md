# Projet_LU2IN006

--compte rendu à mettre au propre en pdf à la fin--

# Projet : Réalisation d'un simulateur de CPU

Nous allons implémenter une version simplifiée de ce fonctionnement en langage C, en nous concentrant sur un ensemble réduit de registres et de modes d’adressage, tout en conservant les principes fondamentaux du traitement des instructions et de la gestion de la mémoire.

Ce projet a pour objectif de modéliser et implémenter un simulateur de processeur, en reproduisant les principaux mécanismes de fonctionnement d’un CPU réel, de manière simplifiée.

Le processeur (CPU, pour Central Processing Unit) est le cœur de tout système informatique. Il exécute les instructions d’un programme, coordonne l'accès à la mémoire, effectue les calculs et gère le déroulement du programme via un cycle bien défini : fetch(récupération)→ decode → execute.

Éléments principaux simulés :
    Les registres : zones de stockage internes pour les données temporaires (ex. : AX, BX, CX, DX, IP, SP, FLAGS).
    L’unité de contrôle : gère la récupération, le décodage et l'exécution des instructions.
    L’unité arithmétique et logique (ALU) : effectue les opérations mathématiques et logiques.
    L’accès à la mémoire : lecture/écriture de données en RAM avec des stratégies d’adressage simples.

Notre objectif est de programmer une version simplifiée d’un CPU en langage C, en programmant les mécanismes essentiels :
    un ensemble réduit de registres,
    des instructions élémentaires (MOV, ADD, PUSH, POP...),
    la gestion de la mémoire (code, données, pile, extra segment),
    le traitement des instructions avec différents modes d’adressage.


## Description 

Les différents fichiers et ce qu'ils contiennent : 

- hash.c, hash.h : fonctions qui gèrent la table de hachage 
- tests_hash.c : jeu de tests de hash.c

- gestion.c, gestion.h : fonctions qui gèrent les segments 
- tests_gestion.c : jeu de tests de gestion.c

- parser.c, parser.h : fonctions de parsing de fichiers assembleurs et fonctions de gestion des instructions 
- tests_parser.c : jeu de tests de parser.c

- cpu.c, cpu.h : structure du CPU et les fonctions qui le gère
- tests_cpu.c : jeu de tests de cpu.c



### La table de hachage 

On a commencé par implémenter une table de hachage générique en C. 
Cette structure nous permet d’associer des clés de type char* à des valeurs de type void*, cela garantit une grande flexibilité pour stocker des données variées (registres, étiquettes, constantes) dans le simulateur.
Elle résoud les collisions par probing linéaire.

On manipule alors les structures HashEntry (contenant une clé et une valeur) et HashMap (avec une tableau de HashEntry de taille maximale fixe ainsi que sa taille). 

Pour tester celle-ci notre jeu d'essais se base sur l'insertion de plusieurs paires clé / valeur dont on vérifie la bonne récupération des valeurs et la bonne suppression avec (remove). Ensuite, lorsqu'on vérifie la valeur supprimée, la recherche doit correctement échouer.

Même si cette table utilise un sondage linéaire simple (peut être lent si la table est très remplie), la performance est acceptable pour des volumes limités :
- Insertion, suppression et recherche ont un coût moyen en O(1) si la charge est faible.
En cas de nombreuses collisions, le coût peut monter à O(n), mais le mécanisme de TOMBSTONE permet de maintenir les performances correctes lors de  l'insertion.



### Mémoire dynamique 

Ensuite, on implémente un gestionnaire de mémoire dynamique, capable d’allouer et de libérer des segments mémoire de manière flexible. Il maintient une liste chaînée des zones libres et une table de hachage pour les segments alloués, en limitant la fragmentation grâce à un mécanisme de fusion lors de la libération.

On manipule alors les structures Segment (qui représente un bloc mémoire avec la position de début en adresse du segment dans la mémoire, la taille du segment et le pointeur vers le segment suivant) et MemoryHandler (structure centrale qui gère la mémoire).

Pour expliquer schématiquement : 
- Avant toute allocation :
            free_list: [ start = 0, size = 1024 ]
            allocated: {}
- Après create_segment(handler, "data", 200, 100) :
            free_list: [ start = 0, size = 200 ] → [ start = 300, size = 724 ]
            allocated: { "data": [200, 100] }
- Après remove_segment(handler, "data") :
            free_list: [ start = 0, size = 1024 ]
            allocated: {}

Nos jeux d'essais vont alors tester : 
- Allocation de plusieurs segments avec des adresses différentes
- Tentatives d’allocations invalides (segments qui se chevauchent, hors des zones libres)
- Libérations avec fusion automatique des segments (à gauche, à droite, ou les deux)
- Affichage de l’état de free_list et de allocated après chaque opération

Pour ce qui est des performances : 
L’allocation a une complexité en O(n), avec n le nombre de segments libres.
L’insertion dans la table allocated se fait en O(1) (grâce à la table de hachage).
La libération et la fusion sont également en theta(n) (pire des cas).


### Le parser 
Ce parser est capable de lire un programme en pseudo-assembleur structuré en deux sections : .DATA (déclaration de variables) et .CODE (instructions exécutables). 
Il doit extraire et organiser ces informations dans une structure exploitable (ParserResult), en analysant les instructions, les labels, et les adresses mémoire qui sont associées.

On manipule alors les structures Instruction (dans laquelle on différenciera .DATA : mnemonic = nom, operand1 = type, operand2 = valeur(s) et .CODE : mnemonic = instruction, operand1 et operand2 = opérandes)
et ParserResult (représentant le résultat du Parser).

Schématiquement : 
              .DATA
--------------------------------
x     DW   42       → addr 0
arr   DB   20..23   → addr 1..4
y     DB   10       → addr 5

          .CODE
--------------------------------
start: MOV AX, x    → [0]
loop:  ADD AX, y    → [1]
       JMP loop     → [2]

labels → { start: 0, loop: 1 }
memory_locations → { x: 0, arr: 1, y: 5 }

Pour les performances : 
Le parser fonctionne en O(n), avec n le nombre de lignes dans le fichier.


### Le CPU

D'abord on simule l’allocation mémoire pour les variables d’un programme en pseudo-assembleur.
C'est un CPU virtuel capable de :
    Gérer un segment mémoire (DS), Stocker et lire des données, Initialiser des registres, Afficher le contenu du segment de données.

On manipule alors la structure CPU qui a un gestionnaire de mémoire, une table de hachage des registres du CPU (clés : noms registres et valeurs : contenues dans les registres) et une autre des valeurs immédiates du fichier en pseudo-assembleur (clés : noms des valeurs constantes et valeurs :des constantes).

Les instructions sont exécutées en utilisant fetch_next_instruction (renvoie un pointeur vers la prochaine instruction à exécuter).

On peut y gérer différents types d'adressage : 
les valeurs immédiates (MOV AX,0), les registres (MOV AX,BX), adresse mémoire directe (MOV AX, [0]), adresse mémoire indirecte (MOV AX,[BX]) et adressage avec préfixe de segment explicite (MOV [ES:AX], 10).

### La pile

On fait ensuite l'implémentation d’un segment mémoire dédié à la pile (stack segment, SS). 
Ce segment de pile sert à gérer les données temporaires, telles que les variables locales ou les valeurs d’expression, pendant l'exécution d’un programme.

Les registres utilisés sont :
    SP (Stack Pointer) : pointe sur le sommet de la pile (dernière case utilisée).
    BP (Base Pointer) : pointe vers le bas de la pile (valeur maximale d’adresse dans le segment SS).

Les mnémoniques associées sont : 
    PUSH : Récupère la valeur depuis un registre source (ou AX si rien n’est spécifié) et utilise push_value(cpu, valeur) pour la stocker sur la pile et mettre à jour le registre SP.
    POP : Dépile une valeur de la pile via pop_value(cpu, &valeur) au sommet, et stocke la valeur dans dest (ou AX par défaut), puis met à jour SP.

La taille de la pile est par défaut de 128.


### Gestion de l'Extra Segment 

On gère la mémoire avec les mnémoniques ALLOC et FREE gèrées par handle_instruction.
On simule alors un comportement proche de la mémoire dynamique (comme malloc en C), avec une stratégie d’allocation personnalisable :
    - First Fit (0) : première case mémoire libre 
    - Best Fit (1) : meilleur bloc mémoire (proche taille demandée)
    - Worst Fit (2) : plus grande case mémoire libre 

        1. Lire AX → taille demandée
        2. Lire BX → stratégie d’allocation
        3. Appeler find_free_address_strategy() pour localiser un bloc libre
        4. Si bloc trouvé :
            - Allouer le segment
            - Initialiser à 0
            - Mettre l’adresse dans ES
            - ZF ← 0
        5. Sinon :
            - ES ← -1
            - ZF ← 1

Et FREE, un comportement similaire à free en C, libérant l'extra segment.

        1. Lire l’adresse dans ES
        2. Libérer chaque case du segment ES
        3. Supprimer ES de la table des segments alloués
        4. Remettre ES ← -1


                Par exemple, 

                            MOV AX, 20       ; Taille du segment ES = 20
                            MOV BX, 0        ; Stratégie First Fit
                            ALLOC            ; Demande d’allocation → ES = adresse allouée du bloc trouvé ou -1 si pas trouvé
                            MOV [ES:AX], 10  ; Place la valeur 10 à l’adresse de la case 21 de ES
                            FREE             ; Libère l’espace mémoire occupé par ES


-------------------------------------------

                        Mémoire principale (en descendant)
                        +-----------------------------+
                        |          CS (Code)          | ← Instructions du programme
                        +-----------------------------+
                        |          DS (Data)          | ← Variables globales
                        +-----------------------------+
                        |          SS (Stack)         | ← Variables locales / Appels fonctions
                        |     ^                       |
                        |     |                         ← SP (Stack Pointer) : sommet de la pile
                        |     BP (Base Pointer)         ← Référence stable pour les fonctions
                        +-----------------------------+
                        |      (Zone libre)           |
                        |-----------------------------| ← Allocation dynamique possible
                        |          ES (Extra)         | ← Alloué dynamiquement selon stratégie choisie 
                        +-----------------------------+
