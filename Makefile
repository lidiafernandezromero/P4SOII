# Makefile - Práctica 4, Sistemas Operativos 2
# para automatizar la compilación de vuestro proyecto.

# Autoras: Lidia Fernández y Maria Farelo
#
#   make        compila con -O2 (para medir tiempos)
#   make debug  vuelve a compilar con -g (para Valgrind y Callgrind)
#   make clean  borra los ejecutables y los .o
#
# Cuando hagamos paralelo.c y prodcons.c los añadiremos a PROGS con -pthread.

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=gnu11
PROGS   = secuencial

# módulos que compartirán las tres versiones
COMMON  = csv.o catalogo.o registro.o resultados.o

.PHONY: all debug clean

all: $(PROGS)

secuencial: secuencial.o $(COMMON)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
	/*
	#-c: compila el código, pero no genera todavía un ejecutable.
	# "$<": representa el primer archivo de dependencia (csv.c).
	# "$@": representa el archivo que queremos generar (csv.o).
	*/
	

# si cambia un .h se vuelve a compilar lo que lo incluye
csv.o:        csv.c csv.h
catalogo.o:   catalogo.c catalogo.h csv.h
registro.o:   registro.c registro.h catalogo.h csv.h
resultados.o: resultados.c resultados.h registro.h catalogo.h
secuencial.o: secuencial.c catalogo.h csv.h registro.h resultados.h

# hacemos clean primero para que se recompile todo con -g
debug: CFLAGS += -g
debug: clean all

clean:
	rm -f $(PROGS) *.o
