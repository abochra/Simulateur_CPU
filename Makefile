# Fichier Makefile 

# Nom de l'exec 
EXEC = prog

# liste des fichiers sources 
SRC = tests_hash.c hash.c 

# liste des fichiers objets qui leurs correspond 
OBJ = tests_hash.o hash.o

# le compilateur 
CC = gcc 

# les options de compilations 
CFLAGS = -Wall -g 

# regle principale : compilation de l'exec 
$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $(EXEC) $(OBJ)

# compil des .o en .c (% : tout fichier ayant le motif qui suit)
# ex : hash.o: hash.c hash.h
#			gcc -Wall -g -c hash.c -o hash.o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# nettoyage des fichiers objets et de l'exec
clean:
	rm -f $(OBJ) $(EXEC)
