/*
 * paralelo.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Versión paralela. Uso: ./secuencial catalogo.csv medidas.csv
 *
 * Pasos:
 *  1. cargar el catálogo
 *  2. preparar los resultados (uno por ID)
 *  3. leer el fichero de medidas una sola vez, línea a línea
 *  4. imprimir la tabla por stdout y liberar la memoria
 *
 * Los errores van siempre por stderr para no mezclarlos con la tabla.
 */