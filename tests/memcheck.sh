#!/bin/bash
# memcheck.sh - Memcheck (y opcionalmente Helgrind) de las tres versiones
# Práctica 4 - Sistemas Operativos 2
# Autoras: Lidia Fernández y Maria Farelo
#
# Uso (en la MV, desde la carpeta src, tras "make debug"):
#   ./tests/memcheck.sh catalogo.csv XVPCA_small.csv
#
# Configuraciones pequeñas del enunciado: paralelo H=2 N=10 y prodcons H=2 N=10 B=2.
# Memcheck va con --error-exitcode=1: el script falla si hay errores o fugas.
# Helgrind (con HELGRIND=1) busca condiciones de carrera y errores de uso de mutex.

cd "$(dirname "$0")/.." || exit 1
CAT=$1; MED=$2
[ -n "$CAT" ] && [ -n "$MED" ] || { echo "Uso: $0 catalogo.csv medidas.csv"; exit 1; }
command -v valgrind > /dev/null || { echo "valgrind no está instalado"; exit 1; }

MC="valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all --error-exitcode=1 -q"
fallos=0
for cmd in "./secuencial $CAT $MED" \
           "./paralelo $CAT $MED 2 10" \
           "./prodcons $CAT $MED 2 10 2" \
           "./prodcons $CAT $MED 3 1 1"; do
    echo "== memcheck: $cmd"
    $MC $cmd > /dev/null || fallos=$((fallos + 1))
    if [ -n "$HELGRIND" ]; then
        echo "== helgrind: $cmd"
        valgrind --tool=helgrind --error-exitcode=1 -q $cmd > /dev/null || fallos=$((fallos + 1))
    fi
done
echo; [ $fallos -eq 0 ] && echo "Sin errores" || echo "$fallos ejecuciones con errores"
[ $fallos -eq 0 ]
