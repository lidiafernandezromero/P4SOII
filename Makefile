# Makefile - Práctica 4, Sistemas Operativos 2
# para automatizar la compilación de vuestro proyecto.

# Autoras: Lidia Fernández y Maria Farelo
#
#   make        compila con -O2 (para medir tiempos)
#   make debug  vuelve a compilar con -g (para Valgrind y Callgrind)
#   make clean  borra los ejecutables y los .o
#
CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=gnu11
PROGS   = secuencial paralelo

# módulos que compartirán las tres versiones
COMMON  = csv.o catalogo.o registro.o resultados.o

.PHONY: all debug clean

all: $(PROGS)

secuencial: secuencial.o $(COMMON)
	$(CC) $(CFLAGS) $^ -o $@

paralelo: paralelo.o args.o bloque.o lector.o resultados_compartidos.o $(COMMON)
	$(CC) $(CFLAGS) -pthread $^ -o $@

paralelo.o lector.o resultados_compartidos.o: CFLAGS += -pthread

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# si cambia un .h se vuelve a compilar lo que lo incluye
csv.o:        csv.c csv.h
catalogo.o:   catalogo.c catalogo.h csv.h
registro.o:   registro.c registro.h catalogo.h csv.h
resultados.o: resultados.c resultados.h registro.h catalogo.h
secuencial.o: secuencial.c catalogo.h csv.h registro.h resultados.h
paralelo.o: paralelo.c args.h bloque.h lector.h resultados_compartidos.h catalogo.h registro.h resultados.h csv.h
args.o: args.c args.h
bloque.o: bloque.c bloque.h csv.h
lector.o: lector.c lector.h bloque.h csv.h
resultados_compartidos.o: resultados_compartidos.c resultados_compartidos.h resultados.h

# hacemos clean primero para que se recompile todo con -g
debug: CFLAGS += -g
debug: clean all

clean:
	rm -f $(PROGS) *.o
