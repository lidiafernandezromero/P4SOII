/*
 * procesar.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 */
#include <stdio.h>
#include "procesar.h"
#include "csv.h"
#include "registro.h"

FILE *medidas_abrir(const char *ruta)
{
    char cabecera[LINE_MAX_LEN];
    FILE *f = fopen(ruta, "r");

    if (f == NULL) {
        perror(ruta);
        return NULL;
    }
    if (csv_leer_linea(f, cabecera) != 1) {
        fprintf(stderr, "%s: línea 1: cabecera ausente o demasiado larga\n", ruta);
        fclose(f);
        return NULL;
    }
    return f;
}

int procesar_bloque(bloque *b, const catalogo *cat, resumen_fila *resumenes,
                    resultados_compartidos *comp, estado_error *err,
                    const char *ruta)
{
    registro reg;
    char mensaje[ERR_MSG_LEN];

    for (int i = 0; i < b->nelems; i++) {
        reg_estado e = validar_registro(b->lineas[i], cat, &reg);
        if (e != REG_OK) {
            snprintf(mensaje, sizeof(mensaje), "%s: línea %ld: %s",
                     ruta, b->numeros_linea[i], registro_error_str(e));
            estado_error_registrar(err, b->numeros_linea[i], mensaje);
            return -1;
        }
        resumen_calcular(&reg, &resumenes[i]);
    }

    if (resultados_aplicar_bloque(comp, resumenes, b->nelems) != 0) {
        snprintf(mensaje, sizeof(mensaje),
                 "%s: error actualizando los resultados", ruta);
        estado_error_registrar(err, 0, mensaje);
        return -1;
    }
    return 0;
}
