#!/bin/bash
# run_tests_conc.sh - pruebas de las versiones concurrentes (paralelo y prodcons)
# Práctica 4 - Sistemas Operativos 2
# Autoras: Lidia Fernández y Maria Farelo
#
# Uso (desde la carpeta src, después de make):
#   ./tests/run_tests_conc.sh                  # los programas normales
#   SUFIJO=_tsan ./tests/run_tests_conc.sh     # con ThreadSanitizer (make sanitizers)
#   SUFIJO=_asan ./tests/run_tests_conc.sh     # con AddressSanitizer y UBSan
#
# La idea es que la versión secuencial es la referencia: para cualquier
# fichero y cualquier combinación de H, N (y B) las versiones concurrentes
# tienen que dar exactamente la misma salida por stdout, el mismo mensaje por
# stderr y el mismo código de salida.

cd "$(dirname "$0")/.." || exit 1
SEC=./secuencial
PAR=./paralelo${SUFIJO}
PC=./prodcons${SUFIJO}
T=tests
CAT=$T/catalogo_test.csv

for p in $SEC $PAR $PC; do
    [ -x "$p" ] || { echo "Falta $p: compila con make (o make sanitizers)"; exit 1; }
done

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

# timeout no existe en macOS: usamos perl (alarm) si hace falta.
# Si se pasa el tiempo el programa muere con código 124 (timeout) o 142 (SIGALRM).
limite() {
    if command -v timeout > /dev/null; then timeout "$@"
    else perl -e 'alarm shift; exec @ARGV' "$@"; fi
}

ok=0; fail=0
pass() { ok=$((ok + 1)); }
bad()  { echo "  FALLO $1"; fail=$((fail + 1)); }

# Combinaciones de hilos H y tamaño de bloque N (y B para prodcons).
# Incluye H > filas, N > filas, N = 1 y B = 1.
CONFIGS=("1 1 1" "1 5 2" "2 1 1" "3 2 2" "4 3 1" "8 1 4" "8 100 3" "16 7 8")

# compara($fichero, $catalogo): ejecuta las 3 versiones y compara todo
comparar() {
    local csv=$1 cat=$2 etiqueta=$3 H N B
    $SEC "$cat" "$csv" > "$TMP/s.out" 2> "$TMP/s.err"; local sec_ec=$?
    for cfg in "${CONFIGS[@]}"; do
        read -r H N B <<< "$cfg"
        for v in par pc; do
            if [ $v = par ]; then
                $PAR "$cat" "$csv" $H $N > "$TMP/c.out" 2> "$TMP/c.err"; local ec=$?
                nombre="paralelo H=$H N=$N"
            else
                $PC "$cat" "$csv" $H $N $B > "$TMP/c.out" 2> "$TMP/c.err"; local ec=$?
                nombre="prodcons H=$H N=$N B=$B"
            fi
            if [ $ec -ne $sec_ec ]; then bad "$etiqueta ($nombre): código $ec, secuencial $sec_ec"
            elif ! cmp -s "$TMP/c.out" "$TMP/s.out"; then bad "$etiqueta ($nombre): stdout distinto"
            elif ! cmp -s "$TMP/c.err" "$TMP/s.err"; then
                bad "$etiqueta ($nombre): stderr distinto: $(cat "$TMP/c.err") / $(cat "$TMP/s.err")"
            else pass; fi
        done
    done
}

echo "== Ficheros correctos (comparados con .esperado y con secuencial)"
for csv in $T/ok_*.csv; do
    name=$(basename "$csv" .csv)
    for prog in "$PAR $CAT $csv 3 2" "$PC $CAT $csv 3 2 2"; do
        $prog > "$TMP/out" 2> "$TMP/err"; ec=$?
        if [ $ec -ne 0 ] || [ -s "$TMP/err" ]; then bad "$name: $prog -> código $ec"
        elif ! diff -q "$TMP/out" "$T/$name.esperado" > /dev/null; then bad "$name: $prog -> salida distinta"
        else pass; fi
    done
    comparar "$csv" "$CAT" "$name"
done

echo "== Ficheros con errores (mismo mensaje que secuencial, sin tabla)"
for csv in $T/err_*.csv; do
    name=$(basename "$csv" .csv)
    linea=$(echo "$name" | sed -E 's/^err_l([0-9]+)_.*/\1/')
    $PAR "$CAT" "$csv" 3 2 > "$TMP/out" 2> "$TMP/err"; ec=$?
    if [ $ec -eq 0 ] || [ -s "$TMP/out" ] || ! grep -q "línea $linea:" "$TMP/err"; then
        bad "$name (paralelo): ec=$ec, $(cat "$TMP/err")"
    else pass; fi
    $PC "$CAT" "$csv" 3 2 2 > "$TMP/out" 2> "$TMP/err"; ec=$?
    if [ $ec -eq 0 ] || [ -s "$TMP/out" ] || ! grep -q "línea $linea:" "$TMP/err"; then
        bad "$name (prodcons): ec=$ec, $(cat "$TMP/err")"
    else pass; fi
    comparar "$csv" "$CAT" "$name"
done

echo "== Fichero grande (filas aleatorias, vacío en horas, empates)"
"$T/gen_datos.sh" 3000 > "$TMP/grande.csv"
comparar "$TMP/grande.csv" "$CAT" "grande"

echo "== Fichero grande con errores en medio (siempre debe salir el primero)"
# Estropeamos varias líneas: la 2500 y la 700 (con valor basura) y la 1800 (ID fuera de rango).
awk 'NR==2500 {$0="1,2020-01-01,zz"} NR==700 {$0="2,2020-01-01,zz"} NR==1800 {$0="77,2020-01-01"} {print}' \
    "$TMP/grande.csv" > "$TMP/grande_err.csv"
comparar "$TMP/grande_err.csv" "$CAT" "grande_err"
# Una línea demasiado larga muy abajo, con un error normal más arriba
{ head -n 1999 "$TMP/grande.csv"; echo "1,2020-01-01,zz"; head -n 2500 "$TMP/grande.csv" | tail -n 400
  printf '1,2020-01-01,%0600d\n' 1; tail -n 400 "$TMP/grande.csv"; } > "$TMP/grande_err2.csv"
comparar "$TMP/grande_err2.csv" "$CAT" "grande_err2"
# Solo la línea larga (sin otros errores)
{ head -n 1500 "$TMP/grande.csv"; printf '1,2020-01-01,%0600d\n' 1; tail -n 400 "$TMP/grande.csv"; } > "$TMP/grande_err3.csv"
comparar "$TMP/grande_err3.csv" "$CAT" "grande_err3"

echo "== Repetimos 30 veces con muchos hilos (carreras / interbloqueos)"
$SEC "$CAT" "$TMP/grande.csv" > "$TMP/s.out"
for i in $(seq 1 30); do
    limite 60 $PAR "$CAT" "$TMP/grande.csv" 16 $((i % 7 + 1)) > "$TMP/c.out" 2>/dev/null
    cmp -s "$TMP/c.out" "$TMP/s.out" && pass || bad "paralelo repetición $i"
    limite 60 $PC "$CAT" "$TMP/grande.csv" 16 $((i % 7 + 1)) $((i % 3 + 1)) > "$TMP/c.out" 2>/dev/null
    cmp -s "$TMP/c.out" "$TMP/s.out" && pass || bad "prodcons repetición $i (¿bloqueado?)"
done

echo "== Argumentos"
# cada línea: programa y argumentos que deben hacer fallar
malos=(
    "$PAR"
    "$PAR $CAT $T/ok_ceros.csv 2"
    "$PAR $CAT $T/ok_ceros.csv 2 3 4"
    "$PAR $CAT $T/ok_ceros.csv 0 2"
    "$PAR $CAT $T/ok_ceros.csv 2 0"
    "$PAR $CAT $T/ok_ceros.csv -1 2"
    "$PAR $CAT $T/ok_ceros.csv 2 abc"
    "$PAR $CAT $T/ok_ceros.csv 2x 2"
    "$PAR $CAT $T/ok_ceros.csv 99999999999 2"
    "$PAR $CAT $T/ok_ceros.csv 2 ''"
    "$PAR no_existe.csv $T/ok_ceros.csv 2 2"
    "$PAR $CAT no_existe.csv 2 2"
    "$PC"
    "$PC $CAT $T/ok_ceros.csv 2 2"
    "$PC $CAT $T/ok_ceros.csv 2 2 2 2"
    "$PC $CAT $T/ok_ceros.csv 0 2 2"
    "$PC $CAT $T/ok_ceros.csv 2 0 2"
    "$PC $CAT $T/ok_ceros.csv 2 2 0"
    "$PC $CAT $T/ok_ceros.csv 2 2 -3"
    "$PC $CAT $T/ok_ceros.csv 2 2 abc"
    "$PC no_existe.csv $T/ok_ceros.csv 2 2 2"
    "$PC $CAT no_existe.csv 2 2 2"
)
for cmd in "${malos[@]}"; do
    eval "$cmd" > "$TMP/out" 2> "$TMP/err"; ec=$?
    if [ $ec -eq 0 ] || [ -s "$TMP/out" ] || [ ! -s "$TMP/err" ]; then
        bad "debería fallar con mensaje y sin stdout: $cmd"
    else pass; fi
done

# N enorme: la reserva puede fallar, pero nunca debe colgarse ni dar tabla a medias
# (con sanitizers se salta: reservar tanta memoria virtual con TSan es lentísimo)
[ -z "$SUFIJO" ] && for cmd in "$PAR $CAT $T/ok_ceros.csv 2 2000000000" "$PC $CAT $T/ok_ceros.csv 2 2000000000 2"; do
    limite 30 $cmd > "$TMP/out" 2> "$TMP/err"; ec=$?
    if [ $ec -eq 124 ] || [ $ec -eq 142 ]; then bad "se cuelga con N enorme: $cmd"
    elif [ $ec -ne 0 ] && [ -s "$TMP/out" ]; then bad "tabla parcial con N enorme: $cmd"
    else pass; fi
done

echo
echo "Resultado: $ok correctos, $fail fallos"
[ $fail -eq 0 ]
