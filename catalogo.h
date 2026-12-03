/*
 * catalogo.h
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Catálogo de parejas estación-contaminante. Como los IDs van de 0 a K-1
 * sin saltos, lo guardamos en un array y el ID es directamente la posición.
 */
#ifndef CATALOGO_H
#define CATALOGO_H

#include <stddef.h>

/* Solo guardamos los campos que salen en la tabla final */
typedef struct {
    char *codi_eoi;   /* código de estación, como texto para no perder los ceros */
    char *magnitud;   /* código del contaminante (por ejemplo "8" es NO2) */
    char *unidad;     /* por ejemplo "ug/m3" */
} entrada_catalogo;

typedef struct {
    entrada_catalogo *entradas;
    size_t k;                    /* número de entradas */
} catalogo;

/* Carga el catálogo. Devuelve 0 si va bien y -1 si hay algún error
 * (el mensaje ya se ha escrito por stderr y no hay que liberar nada). */
int catalogo_cargar(catalogo *cat, const char *ruta);

/*Libera toda la memoria dinámica utilizada por el catálogo*/
void catalogo_liberar(catalogo *cat);

#endif
