#!/bin/bash
# bench.sh - experimentos de rendimiento (protocolo del enunciado, apartado 7)
# Práctica 4 - Sistemas Operativos 2
# Autoras: Lidia Fernández y Maria Farelo
#
# Uso (desde la carpeta src, después de make, en la MV y SIN Valgrind):
#   ./tests/bench.sh catalogo.csv XVPCA.csv [repeticiones] > tiempos.csv
#
# Qué hace:
#  1. Apunta CPU lógicas, memoria, sistema y compilador (stderr).
#  2. Mide la versión secuencial.
#  3. Fase "lectura compartida": paralelo con H=1,2,4 x N=1,100,1000 y
#     H=2 N=10 (10 configuraciones).
#  4. Elige N para prodcons: el N con menor tiempo medio para H=2 y, si otros
#     N quedan a menos de un 5 % de ese mínimo, el menor N de ellos.
#  5. Fase productor-consumidor: prodcons con ese N, H=1,2,4 x B=1,4
#     (y B=16 si se define B16=1).
#  6. Imprime una tabla CSV con media, desviación estándar muestral y
#     aceleración S = T_secuencial / T_version.
#
# Para cada configuración: 1) comprueba que la salida es idéntica a la del
# secuencial (cmp) y que presentes+ausentes = 24 x filas; 2) hace una
# ejecución previa que no se cuenta; 3) hace REP ejecuciones (mínimo 3)
# con stdout a /dev/null (siempre el mismo destino) y una detrás de otra.
# El tiempo es el real (reloj de pared) en segundos.

cd "$(dirname "$0")/.." || exit 1
CAT=$1; MED=$2; REP=${3:-5}
[ -n "$CAT" ] && [ -n "$MED" ] || { echo "Uso: $0 catalogo.csv medidas.csv [repeticiones]" >&2; exit 1; }
[ "$REP" -ge 3 ] 2>/dev/null || { echo "Hacen falta al menos 3 repeticiones" >&2; exit 1; }
for p in secuencial paralelo prodcons; do
    [ -x ./$p ] || { echo "Falta ./$p: compila con make" >&2; exit 1; }
done

TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
FILAS=$(( $(wc -l < "$MED") - 1 ))

echo "== Sistema ==" >&2
{
    echo "fecha:        $(date)"
    echo "sistema:      $(uname -sr)"
    echo "CPU lógicas:  $( (nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || getconf _NPROCESSORS_ONLN) )"
    echo "memoria:      $( (free -h 2>/dev/null | awk '/Mem:/ {print $2}') || true) $(sysctl -n hw.memsize 2>/dev/null)"
    echo "compilador:   $(gcc --version | head -n 1)"
    echo "fichero:      $MED ($FILAS filas de datos)"
    echo "repeticiones: $REP (más una previa sin contar)"
} >&2

# Tiempo real en segundos de una ejecución (stdout a /dev/null).
tiempo() {
    perl -MTime::HiRes=time -e '
        my $t0 = time; my $pid = fork();
        if (!$pid) { open STDOUT, ">", "/dev/null"; open STDERR, ">", "/dev/null"; exec @ARGV or exit 127 }
        waitpid($pid, 0); printf "%.6f\n", time - $t0; exit($? >> 8)' "$@"
}

# medir etiqueta prog args... -> escribe "media sd" en $TMP/res y comprueba la salida
medir() {
    local prog=$1; shift
    "$prog" "$@" > "$TMP/out" 2> /dev/null
    if ! cmp -s "$TMP/out" "$TMP/ref"; then echo "  ¡¡ SALIDA DISTINTA a la secuencial: $prog $* !!" >&2; fi
    tiempo "$prog" "$@" > /dev/null          # ejecución previa, no cuenta
    : > "$TMP/tiempos"
    for _ in $(seq 1 "$REP"); do tiempo "$prog" "$@" >> "$TMP/tiempos"; done
    awk '{ s += $1; q += $1 * $1; n++ }
         END { m = s / n; v = (n > 1) ? (q - n * m * m) / (n - 1) : 0; if (v < 0) v = 0
               printf "%.6f %.6f\n", m, sqrt(v) }' "$TMP/tiempos" > "$TMP/res"
}

echo "version,H,N,B,media_s,desv_s,aceleracion"

./secuencial "$CAT" "$MED" > "$TMP/ref"
SUMA_REF=$(awk -F'\t' 'NR>1 {p+=$11; a+=$12} END {print p+a}' "$TMP/ref")
echo "presentes+ausentes = $SUMA_REF; 24 x filas = $((24 * FILAS))" >&2
[ "$SUMA_REF" -eq $((24 * FILAS)) ] || echo "  ¡¡ la suma NO es 24 x filas !!" >&2

medir ./secuencial "$CAT" "$MED"
read -r T_SEC SD_SEC < "$TMP/res"
echo "secuencial,1,-,-,$T_SEC,$SD_SEC,1.00"
echo "secuencial: $T_SEC s (sd $SD_SEC)" >&2

acel() { awk -v a="$T_SEC" -v b="$1" 'BEGIN { printf "%.2f", a / b }'; }

echo "== Fase 1: lectura compartida (paralelo) ==" >&2
declare -A MEDIA_H2     # N -> media con H=2
for cfg in "1 1" "1 100" "1 1000" "2 1" "2 10" "2 100" "2 1000" "4 1" "4 100" "4 1000"; do
    read -r H N <<< "$cfg"
    medir ./paralelo "$CAT" "$MED" "$H" "$N"
    read -r M SD < "$TMP/res"
    [ "$H" -eq 2 ] && MEDIA_H2[$N]=$M
    echo "paralelo,$H,$N,-,$M,$SD,$(acel "$M")"
    echo "paralelo H=$H N=$N: $M s (sd $SD) S=$(acel "$M")" >&2
done

# N para prodcons: mínimo tiempo medio con H=2; entre los que están a menos
# de un 5 % del mínimo, el menor N.
MIN=$(for n in "${!MEDIA_H2[@]}"; do echo "${MEDIA_H2[$n]}"; done | sort -g | head -n 1)
N_PC=$(for n in "${!MEDIA_H2[@]}"; do
           awk -v m="${MEDIA_H2[$n]}" -v min="$MIN" -v n="$n" 'BEGIN { if (m <= min * 1.05) print n }'
       done | sort -n | head -n 1)
echo "== N elegido para prodcons: $N_PC (mínimo con H=2: $MIN s; margen 5 %) ==" >&2

echo "== Fase 2: productor-consumidor (N=$N_PC) ==" >&2
BS="1 4"; [ -n "$B16" ] && BS="1 4 16"
for H in 1 2 4; do for B in $BS; do
    medir ./prodcons "$CAT" "$MED" "$H" "$N_PC" "$B"
    read -r M SD < "$TMP/res"
    echo "prodcons,$H,$N_PC,$B,$M,$SD,$(acel "$M")"
    echo "prodcons H=$H N=$N_PC B=$B: $M s (sd $SD) S=$(acel "$M")" >&2
done; done
