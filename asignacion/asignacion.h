#ifndef ASIGNACION_H
#define ASIGNACION_H

#include "../disco/disco.h"
#include "../archivos/archivo.h"

#define PUNTERO_BYTES 4   /* lo que pesa un puntero a bloque */

typedef enum {
    ASIGNADO,
    SIN_ESPACIO,      /* no quedan bloques libres suficientes */
    FRAGMENTADO       /* hay bloques libres pero no seguidos (solo contigua) */
} Resultado;

typedef struct {
    long bloque_logico;   /* el bloque dentro del archivo */
    long bloque_fisico;   /* dónde está en el disco */
    int  accesos;         /* lecturas de bloques para llegar a él */
} Acceso;

/* Crea un archivo de ese tamaño con el mecanismo elegido. Si hay espacio
 * lo deja en *creado; si no, no toca el disco. */
Resultado asignar(Disco *d, TablaArchivos *t, Mecanismo m, long tamano_bytes, Archivo **creado);

/* libera todos sus bloques y lo marca como eliminado */
void liberar_archivo(Disco *d, TablaArchivos *t, Archivo *a);

/* busca el bloque que tiene la posición (en bytes) dentro del archivo */
Acceso localizar(const Disco *d, Mecanismo m, const Archivo *a, long posicion);

const char *resultado_nombre(Resultado r);

#endif
