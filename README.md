# Práctica 4 - Sistemas Operativos 2 (versión secuencial)

Autoras: Lidia Fernández y Maria Farelo

## Compilar

```bash
make          # -Wall -Wextra -O2 -std=gnu11
make debug    # lo mismo con -g, para Valgrind
make clean    # borra ejecutables y .o
```

## Ejecutar

```bash
./secuencial catalogo.csv XVPCA_small.csv > salida.tsv
```

La tabla sale por stdout. Si hay algún error, sale un mensaje por stderr con
el número de línea (la cabecera es la línea 1), no se imprime la tabla y el
programa termina con código 1.

## Pruebas

```bash
./tests/run_tests.sh                                        # nuestras pruebas
./tests/run_tests.sh XVPCA_small.csv catalogo.csv           # + el fichero pequeño
./tests/run_tests.sh XVPCA_small.csv catalogo.csv ref.tsv   # + la salida de referencia
```

En `tests/` hay un catálogo reducido (`catalogo_test.csv`, IDs del 0 al 9) y:

- `ok_*.csv` con su salida esperada en `ok_*.esperado` (la calculamos a mano):
  una medida, ceros, negativos, empates, horas vacías en medio, un ID solo con
  ausencias, solo cabecera y varios IDs desordenados.
- `err_lN_*.csv`: ficheros con errores. La `N` del nombre es la línea que
  tiene que salir en el mensaje de error.

El script también comprueba que presentes + ausentes = 24 x filas de cada ID
y que si se barajan las filas del fichero la salida no cambia.

## Ficheros

- `secuencial.c`: main, recorrido del fichero e impresión.
- `csv.c/.h`: leer líneas y separarlas por comas sin perder los campos vacíos.
- `catalogo.c/.h`: cargar el catálogo en un array indexado por ID.
- `registro.c/.h`: analizar y validar una línea de medidas.
- `resultados.c/.h`: mínimos, máximos, contadores y tabla de salida.
