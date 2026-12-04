#ifndef ARCHIVO_H
#define ARCHIVO_H

typedef struct {
    int   id;
    int   activo;         /* 0 si ya fue eliminado */
    long  tamano_bytes;
    long *datos;          /* bloques de datos, en el orden del archivo */
    long  n_datos;
    long *indices;        /* bloques índice (solo indexada) */
    long  n_indices;
    long  inicio;         /* primer bloque (solo contigua) */
} Archivo;

typedef struct {
    Archivo **lista;      /* todos los archivos creados, en orden */
    int cantidad;         /* creados en total */
    int capacidad;
    int activos;          /* los que siguen en el disco */
} TablaArchivos;

void tabla_iniciar (TablaArchivos *t);
void tabla_destruir(TablaArchivos *t);

/* agrega un archivo nuevo (activo, con el id siguiente). NULL si no hay memoria */
Archivo *tabla_nuevo(TablaArchivos *t);

/* un archivo activo al azar, o NULL si no queda ninguno */
Archivo *tabla_activo_aleatorio(const TablaArchivos *t, unsigned int *semilla);

long archivo_bloques(const Archivo *a);   /* datos + índice */

#endif
