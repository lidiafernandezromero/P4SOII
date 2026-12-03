/*
 * registro.h
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Análisis de una línea del fichero de medidas: ID,FECHA,H01,...,H24
 *
 * Estas funciones no usan variables globales ni imprimen nada, así en
 * paralelo.c cada hilo las podrá llamar con su bloque sin usar mutex.
 */
#ifndef REGISTRO_H
#define REGISTRO_H

#include "catalogo.h"

#define NUM_HORAS     24
#define CAMPOS_MEDIDA (2 + NUM_HORAS)   /* ID + FECHA + 24 horas = 26 */
#define FECHA_LEN     10                /* "AAAA-MM-DD" */

typedef struct {
    size_t id;
    char   fecha[FECHA_LEN + 1];
    double valor[NUM_HORAS];
    unsigned char presente[NUM_HORAS];  /* 1 si hay medida, 0 si el campo está vacío */
} registro;

/* Errores que puede tener una línea */
typedef enum {
    REG_OK = 0,
    REG_ERR_CAMPOS,     /* no tiene 26 campos */
    REG_ERR_ID,         /* el ID no es un entero o no está en el catálogo */
    REG_ERR_FECHA,      /* la fecha no es AAAA-MM-DD */
    REG_ERR_VALOR       /* una hora no está vacía y tampoco es un número */
} reg_estado;

/* Analiza la línea (la modifica al separarla) y rellena r */
reg_estado validar_registro(char *linea, const catalogo *cat, registro *r);

/* Mensaje de error para cada código, para escribirlo por stderr */
const char *registro_error_str(reg_estado e);

#endif
