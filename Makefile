# Fichier Makefile 

# Nom de l'exec
EXEC = prog

# liste des fichiers sources 
hash_SRC = tests_hash.c hash.c 
gestion_SRC = gestion.c tests_gestion.c
parser_SRC = parser.c tests_parser.c
cpu_SRC = cpu.c tests_cpu.c

# liste des fichiers objets qui leur correspond 
hash_OBJ = $(hash_SRC:.c=.o)
gestion_OBJ = $(gestion_SRC:.c=.o)
parser_OBJ = $(parser_SRC:.c=.o)
cpu_OBJ = $(cpu_SRC:.c=.o)

# le compilateur 
CC = gcc 

# les options de compilations 
CFLAGS = -Wall -g 

# Cibles pour les différents fichiers mains 
MAINS = tests_hash tests_gestion tests_parser tests_cpu

all: $(MAINS)

tests_hash: $(hash_OBJ) 
	$(CC) $(CFLAGS) -o tests_hash $(hash_OBJ)

tests_gestion: $(gestion_OBJ) $(hash_OBJ)
	$(CC) $(CFLAGS) -o tests_gestion $(gestion_OBJ) hash.o

tests_parser: $(parser_OBJ) $(hash_OBJ)
	$(CC) $(CFLAGS) -o tests_parser $(parser_OBJ) hash.o

tests_cpu: $(cpu_OBJ) $(hash_OBJ) $(gestion_OBJ) $(parser_OBJ)
	$(CC) $(CFLAGS) -o tests_cpu $(cpu_OBJ) hash.o parser.o gestion.o

#$(EXEC): $(OBJ)
#	$(CC) $(CFLAGS) -o $(EXEC) $(OBJ)

# compil des .o en .c (% : tout fichier ayant le motif qui suit)
# ex : hash.o: hash.c 
#	gcc -Wall -g -c hash.c -o hash.o

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# nettoyage des fichiers objets et de l'exec
clean:
	rm -f $(cpu_OBJ) $(hash_OBJ) $(gestion_OBJ) $(parser_OBJ) $(MAINS)
