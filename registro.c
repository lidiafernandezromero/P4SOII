/*
 * registro.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include "registro.h"
#include "csv.h"

/*
 * Comprueba que el ID sea un número entero válido y que esté
 * dentro del rango de IDs del catálogo (de 0 a k-1).
 * Devuelve 0 si es correcto y -1 si hay algún error.
 */
static int convertir_id(const char *s, size_t k, size_t *out)
{
    /* Comprobamos que el primer carácter sea un dígito */
    if (!isdigit((unsigned char)s[0]))
        return -1;
    char *fin;

    errno = 0; // errno: para detectar si se ha producido un error en la conversión
    /* convertir la cadena de texto a un entero (long).
     * 10: sistema decimal.
     * fin: apunta al primer carácter que no se ha convertido.  */ 
    long v = strtol(s, &fin, 10);

    /* Comprobamos que no haya habido errores y que se haya
     * convertido toda la cadena, sin dejar caracteres que sobren*/
    if (errno != 0 || *fin != '\0')
        return -1;

   /* Comprobamos que el ID esté dentro del catálogo.
     *IDs válidos: de 0 a k-1   */    
    if ((unsigned long)v >= k)        
        return -1;

    /* Guardamos el ID convertido en la variable indicada por out. */
    *out = (size_t)v;
    return 0;// El ID es válido.
}

/*
 * Fecha "AAAA-MM-DD". La guardamos como texto porque con este formato
 * comparar con strcmp es lo mismo que comparar fechas (lo usamos para
 * los empates). Comprobamos el formato porque la copiamos en un array de
 * 11 posiciones.
 */
static int validar_fecha(const char *s, char *out)
{
    /* longitud fecha esperada */
    if (strlen(s) != FECHA_LEN)
        return -1;
    /* Recorremos todos los caracteres para comprobar el formato. */
    for (int i = 0; i < FECHA_LEN; i++) {
        /* Las posiciones 4 y 7 tienen que tener guiones */
        if (i == 4 || i == 7) {
            if (s[i] != '-')
                return -1;
        /* El resto de posiciones tienen que ser dígitos. */
        } else if (!isdigit((unsigned char)s[i])) {
            return -1;
        }
    }
    /* Copiamos la fecha validada al array de salida.
     * FECHA_LEN + 1: carácter nulo '\0' */
    memcpy(out, s, FECHA_LEN + 1);
    return 0;
}

/*
 * Una hora puede estar vacía (medida ausente) o ser un número decimal.
 * Devuelve 0 si está vacía, 1 si hay número (lo deja en out) y -1 si es
 * incorrecta.
 */
static int validar_valor(const char *s, double *out)
{
    /* Si la cadena está vacía: media ausente */
    if (s[0] == '\0')
        return 0;

    /* strtod también acepta espacios delante, "inf", "nan" y números en
     * hexadecimal ("0x1A"), y eso no lo queremos */
    char c = s[0];

    /* El valor tiene que empezar por un dígito, un signo o un punto. */
    if (!(isdigit((unsigned char)c) || c == '-' || c == '+' || c == '.'))
        return -1;

    /* string pointer break; busca la primera aparición en una cadena de
     * texto de cualquiera de los caracteres especificados en la segunda cadena.*/
    if (strpbrk(s, "xX") != NULL) // Rechazamos la notación hexadecimal, que utiliza x o X. */
        return -1;

    char *fin;
    errno = 0; //inicialización de errno para los errores

    /*fin indica dónde termina la parte numérica convertida*/
    double v = strtod(s, &fin); //string to double

    /* Comprobamos que se haya convertido al menos un carácter
     * y que no queden caracteres sin procesar.      */
    if (fin == s || *fin != '\0')     /* no ha leído todo el campo */
        return -1;

    /* Rechazamos valores infinitos o NaN.*/
    if (!isfinite(v))                 /* ej:"1e999" da infinito */
        return -1;

    *out = v;
    return 1; //número válido
}

/*
 * Parsea una línea del fichero CSV y guarda sus datos en un registro.
 *
 * Primero separa la línea en campos y después valida el ID,
 * la fecha y los valores correspondientes a cada hora.
 */
reg_estado validar_registro(char *linea, const catalogo *cat, registro *r)
{
    /* Array donde se guardan los campos separados de la línea CSV. */
    char *campos[CAMPOS_MEDIDA];

    /* Separamos la línea en campos y comprobamos que tenga
     * exactamente el número de campos esperado.  */ 
    if (csv_split(linea, campos, CAMPOS_MEDIDA) != CAMPOS_MEDIDA)
        return REG_ERR_CAMPOS;

    /* Convertimos y validamos el primer campo: ID */
    if (convertir_id(campos[0], cat->k, &r->id) != 0)
        return REG_ERR_ID;

    /* Validamos el segundo campo: fecha. */
    if (validar_fecha(campos[1], r->fecha) != 0)
        return REG_ERR_FECHA;

    /* Recorremos todos los campos horarios para validar sus valores. */
    for (int h = 0; h < NUM_HORAS; h++) {
        /* Parseamos el campo correspondiente a la hora h. */
        int p = validar_valor(campos[2 + h], &r->valor[h]);

        /* Si devuelve -1, el valor horario no es válido */
        if (p < 0)
            return REG_ERR_VALOR;

        /* Guardamos si existe una medida:
         * 1: hay un valor / 0: campo vacío */
        r->presente[h] = (unsigned char)p;

        /* Si no hay medida, inicializamos el valor a 0.0*/
        if (!p)
            r->valor[h] = 0.0;        /* no se usa, pero así no queda sin inicializar */
    }
    return REG_OK;
}

/* Devuelve una descripción del error producido al procesar un registro */
const char *registro_error_str(reg_estado e)
{
    switch (e) {
    case REG_OK:         return "correcto";
    case REG_ERR_CAMPOS: return "la línea no tiene exactamente 26 campos";
    case REG_ERR_ID:     return "ID no es un entero válido del catálogo";
    case REG_ERR_FECHA:  return "fecha sin formato AAAA-MM-DD";
    case REG_ERR_VALOR:  return "campo horario que no es vacío ni un número finito";
    }
    return "error desconocido";
}
