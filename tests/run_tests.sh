#!/bin/bash
# run_tests.sh - pruebas de la versión secuencial
# Práctica 4 - Sistemas Operativos 2
# Autoras: Lidia Fernández y Maria Farelo
#
# Uso (desde la carpeta src):
#   ./tests/run_tests.sh [XVPCA_small.csv catalogo.csv [referencia.tsv]]
#
# - ok_*.csv: comparamos la salida con ok_*.esperado (hecho a mano) y
#   miramos que presentes + ausentes = 24 x filas de cada ID.
# - err_lN_*.csv: tiene que acabar con código distinto de 0, no escribir
#   nada por stdout y decir "línea N" en el mensaje de error.
# - Si le pasamos el fichero pequeño y el catálogo completo, también
#   mira la suma, que barajando las filas salga lo mismo y, si le damos
#   la referencia, que coincida con ella.

#para situar el script en la carpeta src, independientemente de desde dónde se ejecute
cd "$(dirname "$0")/.." || exit 1
#variables para no tener que escribir las rutas todo el rato:
BIN=./secuencial
T=tests
CAT=$T/catalogo_test.csv

#crear una carpeta temporal para guardar resultados intermedios
TMP=$(mktemp -d)
#trap: cuando termine el script, se borrará esa carpeta y todo su contenido.
trap 'rm -rf "$TMP"' EXIT

#Comprueba que secuencial existe y tiene permisos de ejecución
[ -x "$BIN" ] || { echo "Compila primero con make"; exit 1; }

#contadores de pruebas: superadas / fallidas
ok=0; fail=0

#funciones para actualizar los contadores
#Si una prueba sale bien, muestra OK y suma uno al contador.
pass() { echo "  OK    $1"; ok=$((ok + 1)); }
#Si falla, muestra el nombre de la prueba y el motivo, y suma uno a fail
bad()  { echo "  FALLO $1: $2"; fail=$((fail + 1)); }

#Comprobación de presentes y ausentes!!
# para cada ID de la salida: presentes + ausentes tiene que ser 24 * filas
check_suma() {   # $1 = csv de medidas, $2 = tsv de salida
    #awk: procesa el CSV, -F: separador ',', NR: num línea, NR > 1: ignora cabezera, 
    #$1: 1a columna (ID), n[$1]++: cuenta filas de cada ID, 24 * n[i]: cuántas horas debería tener ese ID
    awk -F, 'NR > 1 { n[$1]++ } END { for (i in n) print i, 24 * n[i] }' "$1" | sort > "$TMP/filas"

    #analiza el TSV que ha generado el programa
    #-F'\t': separador tabulador, $11:PRESENTES, $12 AUSENTES 
    #Calcula la suma de ambas columnas y guarda el resultado en suma.
    awk -F'\t' 'NR > 1 { print $1, $11 + $12 }' "$2" | sort > "$TMP/suma"

    #Compara los dos ficheros. Iguales: éxito. DIferentes: error.
    #-q:quiet, no muestra qué líneas son diferentes
    #> /dev/null: evita mostrar el resultado de la comparación.
    diff -q "$TMP/filas" "$TMP/suma" > /dev/null
}

echo "== Casos correctos"

# Recorre todos los CSV que empiezan por ok_ dentro de tests.
for csv in $T/ok_*.csv; do
    # basename: nombre del fichero sin la ruta ni la extensión .csv.
    name=$(basename "$csv" .csv)

    # Ejecuta el programa con el catálogo de prueba y el CSV actual.
    # > "$TMP/out": guarda stdout, donde estará el TSV.
    # 2> "$TMP/err": guarda stderr, donde estarán los errores.
    # ec=$?: guarda el código de salida del programa.
    $BIN "$CAT" "$csv" > "$TMP/out" 2> "$TMP/err"; ec=$?

    # Comprueba que el programa haya terminado correctamente
    if   [ $ec -ne 0 ];                          then bad "$name" "código de salida $ec"

    # diff -q: comprueba que la salida generada sea igual al fichero esperado.
    elif ! diff -q "$TMP/out" "$T/$name.esperado" > /dev/null; then
        bad "$name" "salida distinta"; 
        # diferencias concretas entre la salida y la esperada.
        diff "$TMP/out" "$T/$name.esperado"  

    # Comprueba que PRESENTES + AUSENTES sea igual a 24 * número de filas.
    elif ! check_suma "$csv" "$TMP/out";         then bad "$name" "presentes+ausentes != 24*filas"

    # -s: comprueba si el fichero existe y tiene contenido.
    # Si stderr tiene contenido, significa que el programa ha escrito un error.
    elif [ -s "$TMP/err" ];                      then bad "$name" "escribe en stderr"

    # Si todas las comprobaciones anteriores se cumplen,  prueba correcta!
    else pass "$name"; fi
done

# Pruebas con ficheros que contienen datos incorrectos.
echo "== Casos de error"

# Recorre todos los CSV que empiezan por err_ dentro de tests.
for csv in $T/err_*.csv; do
    # nombre del fichero sin la ruta ni la extensión
    name=$(basename "$csv" .csv)

    # sed: extrae el número de línea que aparece en el nombre del fichero. -E: expresiones reg extendidas
    # s/ sustituir el texto que coincide con un patrón por otro texto.
    linea=$(echo "$name" | sed -E 's/^err_l([0-9]+)_.*/\1/')

    #  Ejecuta el programa con el fichero incorrecto.
    # Guarda stdout y stderr por separado y recoge el código de salida.
    $BIN "$CAT" "$csv" > "$TMP/out" 2> "$TMP/err"; ec=$?

    # Comprueba que el programa haya detectado el error.
    # Si devuelve 0: ha aceptado el fichero incorrecto.
    if   [ $ec -eq 0 ];                    then bad "$name" "debería fallar"

    # Comprueba que stdout esté vacío. No generar salida TSV si hay error en los datos.
    elif [ -s "$TMP/out" ];                then bad "$name" "escribe en stdout"

    # grep -q: busca un texto sin mostrarlo por pantalla.
    # Comprueba que stderr contenga el número de línea esperado.
    elif ! grep -q "línea $linea:" "$TMP/err"; then 
        # cat: muestra el contenido de stderr para ayudar a identificar el error.
        bad "$name" "no cita la línea $linea: $(cat "$TMP/err")"

    # Si todas las comprobaciones se cumplen, el error se ha detectado correctamente.
    else pass "$name  ->  $(cat "$TMP/err")"; fi
done

# Pruebas de argumentos y de ficheros inexistentes.
echo "== Argumentos"
# Ejecuta el programa sin argumentos.
# > /dev/null: descarta stdout.
# 2>&1: envía también stderr al mismo destino que stdout.
# $? -ne 0: comprueba que el programa devuelva un código distinto de 0.
$BIN > /dev/null 2>&1;                       
[ $? -ne 0 ] && pass "sin argumentos"     || bad "sin argumentos" "código 0"

# Ejecuta el programa con un solo argumento.
# Debe fallar porque necesita exactamente dos argumentos.
$BIN "$CAT" > /dev/null 2>&1;                
[ $? -ne 0 ] && pass "un argumento"       || bad "un argumento" "código 0"

# Ejecuta el programa con tres argumentos.
# También debe fallar porque el número de argumentos no es correcto.
$BIN "$CAT" "$CAT" x > /dev/null 2>&1;       
[ $? -ne 0 ] && pass "tres argumentos"    || bad "tres argumentos" "código 0"

# Ejecuta el programa con un catálogo que no existe. Tiene q fallar al intentar abrirlo
$BIN no_existe.csv "$CAT" > /dev/null 2>&1;  
[ $? -ne 0 ] && pass "catálogo inexistente" || bad "catálogo inexistente" "código 0"

# Ejecuta el programa con un fichero de medidas que no existe. TIene que fallar.
$BIN "$CAT" no_existe.csv > /dev/null 2>&1;  
[ $? -ne 0 ] && pass "medidas inexistente"  || bad "medidas inexistente" "código 0"

# Pruebas adicionales con el fichero pequeño y el catálogo completo.
# $# indica cuántos argumentos se han pasado al propio script.
# -ge 2: comprueba que se hayan pasado al menos dos argumentos.
if [ $# -ge 2 ]; then
    SMALL=$1; FULLCAT=$2
    echo "== $SMALL"

    # Ejecuta el programa con el catálogo completo y el fichero pequeño.
    # Guarda la salida en el fichero temporal small.
    # ||: si la ejecución falla, registra un fallo.
    $BIN "$FULLCAT" "$SMALL" > "$TMP/small" || bad "small" "código de salida"

    # Comprueba que PRESENTES + AUSENTES sea igual a 24 * número de filas.
    # &&: si la función devuelve éxito, registra la prueba como correcta.
    # ||: si devuelve error, registra la prueba como fallida.
    check_suma "$SMALL" "$TMP/small" && pass "presentes+ausentes = 24*filas" || bad "small" "suma incorrecta"

    # Crea una copia del fichero pequeño con las filas en un orden aleatorio.
    # head -n 1: obtiene la primera línea, que es la cabecera.
    # tail -n +2: obtiene todas las líneas a partir de la segunda.
    # shuf: mezcla aleatoriamente las filas.
    # > "$TMP/shuf.csv": guarda el fichero mezclado.
    { head -n 1 "$SMALL"; tail -n +2 "$SMALL" | shuf; } > "$TMP/shuf.csv"

    # Ejecuta el programa con las filas mezcladas.
    # diff -q -: compara la entrada recibida por stdin (-) con el fichero small.
    # > /dev/null: evita mostrar el resultado de la comparación.
    # ||: si son diferentes, la prueba falla.
    $BIN "$FULLCAT" "$TMP/shuf.csv" | diff -q - "$TMP/small" > /dev/null \
        && pass "filas barajadas -> misma salida" || bad "barajado" "la salida depende del orden"

    # Si se ha pasado un tercer argumento, tb se compara con una referencia.
    if [ $# -ge 3 ]; then

        # $3: tercer argumento, que contiene el fichero de referencia.
        # diff -q: comprueba si la salida generada coincide con la referencia.
        # Si no coincide, muestra las primeras diferencias con diff y head.
        diff -q "$TMP/small" "$3" > /dev/null && pass "igual a la referencia $3" \
            || { bad "referencia" "salida distinta"; diff "$TMP/small" "$3" | head; }
    fi
fi

echo
echo "Resultado: $ok correctos, $fail fallos"
# Si fail es 0, devuelve 0 (todas las pruebas han pasado).
# Si fail es mayor que 0, devuelve un código distinto de 0.
[ $fail -eq 0 ]
