#ifndef ENTRADA_H
#define ENTRADA_H

#include <stdio.h>
#include "../disco/disco.h"

typedef struct {
    long disco_mb;
    int  bloque_kb;
    Mecanismo mecanismo;
    long min_kb;         /* rango de tamaños de los archivos */
    long max_kb;
} Parametros;

/* Pregunta los parámetros por 'in' (normalmente stdin) y repite cada
 * pregunta hasta que el valor sea válido. Retorna 0 ok, -1 si se acabó la entrada. */
int entrada_leer(Parametros *p, FILE *in);

#endif
