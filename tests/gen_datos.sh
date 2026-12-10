#!/bin/bash
# gen_datos.sh - genera un fichero de medidas grande y aleatorio
# Autoras: Lidia Fernández y Maria Farelo
#
# Uso: ./tests/gen_datos.sh FILAS [K] > fichero.csv
#   FILAS: número de filas de datos
#   K:     número de IDs (por defecto 10, como catalogo_test.csv)
# Alrededor del 20% de las horas salen vacías y los valores van de -5 a 50
# con un decimal, así hay muchos empates de mínimo y máximo.
awk -v n="$1" -v k="${2:-10}" 'BEGIN {
    srand(42)
    printf "ID,FECHA"
    for (h = 1; h <= 24; h++) printf ",H%02d", h
    printf "\n"
    for (i = 0; i < n; i++) {
        printf "%d,2020-%02d-%02d", int(rand() * k), 1 + int(rand() * 12), 1 + int(rand() * 28)
        for (h = 1; h <= 24; h++) {
            if (rand() < 0.2) printf ","
            else printf ",%.1f", -5 + int(rand() * 551) / 10
        }
        printf "\n"
    }
}'
