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
PROGS   = secuencial paralelo prodcons

# módulos que compartirán las tres versiones
COMMON  = csv.o catalogo.o registro.o resultados.o

# fuentes de las versiones concurrentes (para las versiones con sanitizers)
CONC_SRC = args.c bloque.c lector.c resultados_compartidos.c errores.c procesar.c \
           csv.c catalogo.c registro.c resultados.c

.PHONY: all debug clean sanitizers

all: $(PROGS)

secuencial: secuencial.o $(COMMON)
	$(CC) $(CFLAGS) $^ -o $@

CONC    = args.o bloque.o lector.o resultados_compartidos.o errores.o procesar.o $(COMMON)

paralelo: paralelo.o $(CONC)
	$(CC) $(CFLAGS) -pthread $^ -o $@

prodcons: prodcons.o cola.o $(CONC)
	$(CC) $(CFLAGS) -pthread $^ -o $@

paralelo.o prodcons.o cola.o lector.o resultados_compartidos.o errores.o procesar.o: CFLAGS += -pthread

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# si cambia un .h se vuelve a compilar lo que lo incluye
csv.o:        csv.c csv.h
catalogo.o:   catalogo.c catalogo.h csv.h
registro.o:   registro.c registro.h catalogo.h csv.h
resultados.o: resultados.c resultados.h registro.h catalogo.h
secuencial.o: secuencial.c catalogo.h csv.h registro.h resultados.h
paralelo.o:   paralelo.c args.h bloque.h catalogo.h errores.h lector.h procesar.h resultados.h resultados_compartidos.h
prodcons.o:   prodcons.c args.h bloque.h catalogo.h cola.h errores.h lector.h procesar.h resultados.h resultados_compartidos.h
args.o:       args.c args.h
bloque.o:     bloque.c bloque.h csv.h
cola.o:       cola.c cola.h bloque.h
errores.o:    errores.c errores.h
lector.o:     lector.c lector.h bloque.h csv.h
procesar.o:   procesar.c procesar.h bloque.h catalogo.h csv.h errores.h registro.h resultados.h resultados_compartidos.h
resultados_compartidos.o: resultados_compartidos.c resultados_compartidos.h resultados.h

# hacemos clean primero para que se recompile todo con -g
debug: CFLAGS += -g
debug: clean all

# paralelo y prodcons con ThreadSanitizer y con AddressSanitizer+UBSan,
# para comprobar que no hay carreras de datos ni errores de memoria
SAN = -Wall -Wextra -g -O1 -std=gnu11 -pthread

sanitizers:
	$(CC) $(SAN) -fsanitize=thread paralelo.c $(CONC_SRC) -o paralelo_tsan
	$(CC) $(SAN) -fsanitize=thread prodcons.c cola.c $(CONC_SRC) -o prodcons_tsan
	$(CC) $(SAN) -fsanitize=address,undefined paralelo.c $(CONC_SRC) -o paralelo_asan
	$(CC) $(SAN) -fsanitize=address,undefined prodcons.c cola.c $(CONC_SRC) -o prodcons_asan

clean:
	rm -f $(PROGS) *.o *_tsan *_asan
