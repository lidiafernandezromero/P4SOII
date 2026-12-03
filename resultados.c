/*
 * resultados.c
 * Práctica 4 - Sistemas Operativos 2
 *
 * Fichero encargado de calcular, almacenar, actualizar y mostrar 
 * los resultados estadísticos de las medidas de cada ID del catálogo.
 *
 * Autoras: Lidia Fernández y Maria Farelo
 */
#include <stdlib.h>
#include <string.h>
#include "resultados.h"

/*Para manejar los empates: si dos medidas tienen el mismo valor, 
* nos quedamos con la que tenga la fecha más antigua. 
* Si también tienen la misma fecha, nos quedamos con la hora más pequeña. */
/* devuelve 1 si a es anterior a b (primero fecha y luego hora) */
static int antes(const extremo *a, const extremo *b)
{
    int c = strcmp(a->fecha, b->fecha); //strcmp compara dos cadenas de texto (dos fechas)
    if (c != 0) //0 si las fechas son iguales
        return c < 0; // Devuelve 1 si la fecha de a es anterior a la de b.
    return a->hora < b->hora; // Devuelve 1 si la hora de a es anterior a la de b. 
}

/* comprueba si un nuevo candidato debe sustituir al mínimo actual*/
static int mejor_min(const extremo *cand, const extremo *act)
{
    if (cand->valor != act->valor)  // Si los valores son diferentes
        return cand->valor < act->valor; // Devuelve 1 si el candidato es menor
    return antes(cand, act); // Si son iguales, gana el que pasó antes
} 

/* Comprueba si un nuevo candidato tiene que sustituir al máximo actual */
static int mejor_max(const extremo *cand, const extremo *act)
{
    if (cand->valor != act->valor)// Si los valores son diferentes
        return cand->valor > act->valor; // devuelve 1 si el candidato es mayor.
    return antes(cand, act); // Si son iguales, gana el que pasó antes.
}

/*Reserva e inicializa la memoria donde guardaremos los resultados de cada ID.*/
int resultados_init(resultados *res, size_t k)
{
    res->k = k; // el número de IDs del catálogo.
    res->v = calloc(k > 0 ? k : 1, sizeof *res->v);  // Reservamos memoria y la inicializamos a cero.
    //v: vector donde guardaremos los resultados de cada ID.
    return (res->v == NULL) ? -1 : 0;
}

/*libera la memoria que habíamos reservado para guardar los resultados.*/
void resultados_liberar(resultados *res)
{
    free(res->v); // Liberamos la memoria reservada para los resultados.
    res->v = NULL; //puntero apunte a NULL
    res->k = 0; //Reiniciamos el número de IDs a cero
}

/*calcula los valores mínimos, máximos, presentes y ausentes de UNA sola fila del fichero de medidas.*/
void resumen_calcular(const registro *reg, resumen_fila *rf)
{
    rf->id = reg->id; //copiamos el ID del registro
    rf->presentes = 0; //inicializamos el contador de medidas presentes a cero

    //Recorremos las 24 horas del día:
    for (int h = 0; h < NUM_HORAS; h++) {
        //Comprobamos si hay una medida en esa hora
        if (!reg->presente[h])
            continue;
        //la hay -> guardamos la medida
        extremo cand; // candidato: valor de la medida, hora en la que se tomó, fecha.
        cand.valor = reg->valor[h];
        cand.hora  = h + 1;   /* la posición 0 es la hora 01 */
        memcpy(cand.fecha, reg->fecha, FECHA_LEN + 1); // Copia la fecha que tiene reg dentro de la variable cand

        if (rf->presentes == 0) { 
            // Si es la primera medida, la guardamos como mínimo y máximo
            rf->min = cand;
            rf->max = cand;
        } else {
            // Comprobamos si hay un nuevo mínimo o máximo:       
            if (mejor_min(&cand, &rf->min)) rf->min = cand;
            if (mejor_max(&cand, &rf->max)) rf->max = cand;
        }
        rf->presentes++; // Sumamos una medida presente
    }
    rf->ausentes = NUM_HORAS - rf->presentes; // Calculamos las medidas ausentes
}

/*Función que acumula los resultados de todas las filas que pertenecen al mismo ID.*/
void resultados_actualizar(resultados *res, const resumen_fila *rf)
{
    stats_id *s = &res->v[rf->id]; //la posición del vector v que corresponde al ID de la fila
    //Actualizar los contadores
    s->filas++;
    s->presentes += rf->presentes;
    s->ausentes  += rf->ausentes;

    /*si la fila está vacía, no hay max ni min q actualizar*/
    if (rf->presentes == 0)
        return;                       

    /*Guardar los primeros extremos*/
    if (!s->hay_extremos) { //Si todavía no teníamos ningún mínimo ni máximo para ese ID:
        s->min = rf->min; //guardamos mínimo de la fila.
        s->max = rf->max;//guardamos máx de la fila.
        s->hay_extremos = 1; //indicamos que ya tenemos extremos

    /*Actualizar los extremos*/
    } else {
        if (mejor_min(&rf->min, &s->min)) s->min = rf->min;
        if (mejor_max(&rf->max, &s->max)) s->max = rf->max;
    }
}

/* Imprime por pantalla o en un fichero los resultados de cada ID. */
void resultados_imprimir(const resultados *res, const catalogo *cat, FILE *out)
{
    /* Imprimimos la cabecera de la tabla con los nombres de las columnas.
     * \t: separan los campos con tabulaciones.
     * \n: final de la línea. */
    fputs("ID\tCODI_EOI\tMAGNITUD\tUNIDAD\tMIN\tFECHA_MIN\tHORA_MIN\t"
          "MAX\tFECHA_MAX\tHORA_MAX\tPRESENTES\tAUSENTES\n", out);

    /* Recorremos todos los IDs del catálogo */
    for (size_t id = 0; id < res->k; id++) {
        /* Obtenemos un puntero a las estadísticas del ID actual. */
        const stats_id *s = &res->v[id];

        /* Si este ID no aparece en ninguna fila del fichero,
         * pasamos al siguiente ID sin imprimirlo. */
        if (s->filas == 0)
            continue; 

        /* los datos del catálogo correspondientes a este ID. */            
        const entrada_catalogo *e = &cat->entradas[id];
        /* Imprimimos el ID, el código EOI, la magnitud y la unidad */        
        fprintf(out, "%zu\t%s\t%s\t%s\t", id, e->codi_eoi, e->magnitud, e->unidad);

      /* Si el ID tiene medidas, imprimimos el mínimo,el máximo,
       * sus fechas y horas correspondientes.  */        
        if (s->hay_extremos)
            fprintf(out, "%.3f\t%s\t%02d\t%.3f\t%s\t%02d\t",
                    s->min.valor, s->min.fecha, s->min.hora,
                    s->max.valor, s->max.fecha, s->max.hora);
        /* Si no hay medidas válidas, imprimimos NA en los campos del mín y del máx */
        else
            fputs("NA\tNA\tNA\tNA\tNA\tNA\t", out);   /* solo tiene ausencias */

        /* Imprimimos el número total de medidas presentes y ausentes
         * para este ID y terminamos la línea */            
        fprintf(out, "%ld\t%ld\n", s->presentes, s->ausentes);
    }
}
