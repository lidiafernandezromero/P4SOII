# Práctica 4 - Sistemas Operativos 2

Autoras: Lidia Fernández y Maria Farelo

Tres versiones del mismo programa: dado un catálogo de estaciones y un fichero
de medidas horarias, calcula para cada ID el mínimo y el máximo (con su fecha y
hora) y cuántas medidas hay presentes y ausentes.

- `secuencial`: un solo hilo (versión de referencia).
- `paralelo`: H hilos que se reparten el fichero leyendo bloques de N líneas.
- `prodcons`: el hilo principal es el productor y lee el fichero; H
  consumidores lo analizan. Se comunican con un monitor (búfer circular de B
  bloques).

## Compilar

```bash
make              # -Wall -Wextra -O2 -std=gnu11: secuencial, paralelo y prodcons
make debug        # lo mismo con -g, para Valgrind / Callgrind
make sanitizers   # paralelo y prodcons con ThreadSanitizer y con ASan+UBSan
make clean        # borra ejecutables y .o
```

## Ejecutar

```bash
./secuencial catalogo.csv medidas.csv         > salida.tsv
./paralelo   catalogo.csv medidas.csv H N     > salida.tsv
./prodcons   catalogo.csv medidas.csv H N B   > salida.tsv
```

| Parámetro | Significado |
|-----------|-------------|
| `H` | hilos trabajadores (`paralelo`) o consumidores (`prodcons`) |
| `N` | líneas por bloque |
| `B` | bloques del buffer (solo `prodcons`) |

`H`, `N` y `B` tienen que ser enteros positivos.

La tabla sale por stdout. Si hay algún error, sale un mensaje por stderr con
el número de línea (la cabecera es la línea 1), **no se imprime la tabla** y
el programa termina con código 1. Las tres versiones dan exactamente el mismo
resultado y el mismo mensaje de error: si hay varios errores, las versiones
concurrentes informan del de la línea más baja, igual que la secuencial.

## Cómo funcionan las versiones concurrentes

**`paralelo`.** Hay dos mutex independientes: uno protege la lectura del
fichero (`lector.c`) y otro protege la tabla de resultados
(`resultados_compartidos.c`). Cada hilo repite: coge el mutex de lectura, lee
hasta N líneas en su bloque privado y lo suelta; valida las líneas y calcula
el resumen de cada fila **sin ningún mutex**; y coge el mutex de resultados
una sola vez para sumar todo el bloque. Así el trabajo caro (validar y
convertir) va en paralelo y las secciones críticas son cortas.

**`prodcons`.** El hilo principal crea los H consumidores y después hace de
único productor: lee bloques de hasta N líneas y los inserta en el monitor
(`cola.c`), un búfer circular de B bloques con un mutex y dos variables de
condición (`no_lleno`, `no_vacio`). `monitor_insertar` espera con `while`
mientras el búfer está lleno y `monitor_extraer` mientras está vacío y no
cerrado, sin espera activa. Al terminar el fichero (o si hay un error) el
productor llama a `monitor_cerrar`, que despierta con `broadcast` a todos los
consumidores; estos vacían el búfer y terminan cuando está cerrado y vacío.
Después de cada inserción o extracción se usa `signal` (solo un hilo puede
aprovechar el bloque o el hueco).

Los bloques **no se copian**: insertar y extraer *intercambian* el bloque del
hilo con el de la posición del búfer (solo se mueven punteros). El productor
entrega un bloque lleno y recibe uno vacío; el consumidor entrega uno ya
procesado y recibe uno lleno. En cada instante cada bloque es de un único
hilo o del búfer, así que la lectura y el análisis van sin ningún mutex de
búfer. Hay B (búfer, los reserva y libera el monitor) + 1 (productor) + H
(uno por consumidor) bloques, los dos últimos reservados y liberados por
`main`: (B + H + 1) x N x 512 bytes de líneas.

**Errores.** Cuando un hilo encuentra un error, los demás dejan de leer pero
terminan el bloque que ya tenían (y en `prodcons` se vacía el buffer), porque
puede contener una línea errónea anterior. `errores.c` se queda con el error
de la línea más baja, y `leer_bloque` devuelve las líneas leídas antes de un
error de lectura para que también se validen. Así el mensaje no depende de
cómo se haya repartido el trabajo.

## Pruebas

```bash
./tests/run_tests.sh                                        # secuencial
./tests/run_tests.sh XVPCA_small.csv catalogo.csv [ref.tsv] # + el fichero pequeño
./tests/run_tests_conc.sh                                   # paralelo y prodcons (compara con secuencial)
SUFIJO=_tsan ./tests/run_tests_conc.sh                      # con ThreadSanitizer
SUFIJO=_asan ./tests/run_tests_conc.sh                      # con ASan + UBSan
```

(`make sanitizers` antes de las dos últimas.)

En `tests/` hay un catálogo reducido (`catalogo_test.csv`, IDs del 0 al 9) y:

- `ok_*.csv` con su salida esperada en `ok_*.esperado` (calculada a mano).
- `err_lN_*.csv`: ficheros con errores. La `N` del nombre es la línea que
  tiene que salir en el mensaje. Incluye casos con **varios errores**
  (`err_l3_dos_errores`, `err_l3_error_y_larga`) para comprobar que las
  versiones concurrentes dan el primero.
- `gen_datos.sh FILAS [K]`: genera un fichero grande aleatorio.

`run_tests_conc.sh` usa la versión secuencial como referencia. Para cada
fichero y 8 combinaciones de H, N y B (con H mayor que las filas, N = 1,
B = 1...) comprueba que stdout, stderr y el código de salida son idénticos.
Además prueba un fichero grande, errores a mitad de fichero, líneas demasiado
largas, 30 repeticiones con 16 hilos (carreras e interbloqueos) y los
argumentos incorrectos (H, N o B cero, negativos, texto, ficheros que no
existen, número de argumentos).

## Medir tiempos (protocolo del enunciado, sin Valgrind, en la MV)

```bash
make
./tests/bench.sh catalogo.csv XVPCA.csv 5 > tiempos.csv     # 5 repeticiones
B16=1 ./tests/bench.sh catalogo.csv XVPCA.csv 5 > tiempos.csv   # añade B = 16
```

`bench.sh` apunta CPU lógicas, memoria, sistema y compilador (por stderr), y:
mide el secuencial; mide `paralelo` con H = 1, 2, 4 y N = 1, 100, 1000 más
H = 2, N = 10; elige N para `prodcons` (el de menor tiempo medio con H = 2, o
el menor N dentro de un 5 % de ese mínimo); y mide `prodcons` con H = 1, 2, 4 y
B = 1, 4. Para cada configuración comprueba antes que la salida es idéntica a
la secuencial, hace una ejecución previa sin contar y luego las repeticiones
indicadas (mínimo 3), una detrás de otra y con stdout a `/dev/null`. La tabla
CSV (stdout) tiene media, desviación estándar muestral y aceleración
S = T_secuencial / T_versión. También comprueba que presentes + ausentes es
24 x filas.

`gen_datos.sh` sirve para probar el script sin los ficheros reales.

## Callgrind y Memcheck (en la MV, con Valgrind)

```bash
make debug
valgrind --tool=callgrind --callgrind-out-file=callgrind.out \
    ./secuencial catalogo.csv XVPCA_small.csv > /dev/null
kcachegrind callgrind.out
./tests/memcheck.sh catalogo.csv XVPCA_small.csv      # Memcheck de las 3 versiones
HELGRIND=1 ./tests/memcheck.sh catalogo.csv XVPCA_small.csv   # + Helgrind
```

## Ficheros

- `secuencial.c`: main de la versión secuencial.
- `paralelo.c`: main y trabajadores de la versión paralela.
- `prodcons.c`: main (hilo productor) y consumidores.
- `cola.c/.h`: monitor del búfer circular de bloques (mutex + 2 variables de condición).
- `lector.c/.h`: lectura del fichero por bloques, protegida con mutex.
- `bloque.c/.h`: bloque de N líneas con sus números de línea.
- `resultados_compartidos.c/.h`: tabla de resultados con su mutex.
- `errores.c/.h`: error compartido entre hilos (se queda con la línea más baja).
- `procesar.c/.h`: abrir el fichero y analizar un bloque (común a paralelo y prodcons).
- `args.c/.h`: comprobar que H, N y B son enteros positivos.
- `csv.c/.h`: leer líneas y separarlas por comas sin perder los campos vacíos.
- `catalogo.c/.h`: cargar el catálogo en un array indexado por ID.
- `registro.c/.h`: analizar y validar una línea de medidas.
- `resultados.c/.h`: mínimos, máximos, contadores y tabla de salida.
