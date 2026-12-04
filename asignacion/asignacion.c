#include <stdlib.h>
#include "asignacion.h"

static long dividir_arriba(long a, long b) {
    return (a + b - 1) / b;
}

/* punteros que caben en un bloque índice */
static long punteros_por_bloque(const Disco *d) {
    return disco_bytes_bloque(d) / PUNTERO_BYTES;
}

/* Los índices van encadenados: cada uno guarda P-1 punteros a datos y el
 * último apunta al siguiente índice. El último índice guarda hasta P datos,
 * así k índices alcanzan para k*(P-1)+1 bloques de datos. */
static long indices_necesarios(const Disco *d, long n_datos) {
    long p = punteros_por_bloque(d);
    long k = dividir_arriba(n_datos - 1, p - 1);
    return k < 1 ? 1 : k;
}

/* ocupa los primeros 'cantidad' bloques libres del disco y los anota en destino */
static void tomar_libres(Disco *d, int id, long cantidad, long *destino) {
    long k = 0;
    for (long i = 0; i < d->num_bloques && k < cantidad; i++) {
        if (d->dueno[i] == LIBRE) {
            disco_ocupar(d, i, id);
            destino[k++] = i;
        }
    }
}

Resultado asignar(Disco *d, TablaArchivos *t, Mecanismo m, long tamano_bytes, Archivo **creado) {
    long b = disco_bytes_bloque(d);
    long n_datos, n_indices = 0;

    if (m == ENLAZADA) {
        n_datos = dividir_arriba(tamano_bytes, b - PUNTERO_BYTES);   /* el puntero le quita espacio al bloque */
    } else {
        n_datos = dividir_arriba(tamano_bytes, b);
        if (m == INDEXADA)
            n_indices = indices_necesarios(d, n_datos);
    }

    if (d->libres < n_datos + n_indices)
        return SIN_ESPACIO;

    long inicio = -1;
    if (m == CONTIGUA) {
        inicio = disco_buscar_hueco(d, n_datos);
        if (inicio < 0)
            return FRAGMENTADO;   /* hay espacio pero no seguido */
    }

    long *datos = malloc((size_t)n_datos * sizeof(long));
    long *indices = n_indices > 0 ? malloc((size_t)n_indices * sizeof(long)) : NULL;
    Archivo *a = (datos != NULL && (n_indices == 0 || indices != NULL)) ? tabla_nuevo(t) : NULL;
    if (a == NULL) {
        free(datos);
        free(indices);
        return SIN_ESPACIO;
    }

    if (m == CONTIGUA) {
        for (long i = 0; i < n_datos; i++) {
            disco_ocupar(d, inicio + i, a->id);
            datos[i] = inicio + i;
        }
        a->inicio = inicio;
    } else {
        if (m == INDEXADA)
            tomar_libres(d, a->id, n_indices, indices);
        tomar_libres(d, a->id, n_datos, datos);
    }

    a->tamano_bytes = tamano_bytes;
    a->datos = datos;
    a->n_datos = n_datos;
    a->indices = indices;
    a->n_indices = n_indices;
    *creado = a;
    return ASIGNADO;
}

void liberar_archivo(Disco *d, TablaArchivos *t, Archivo *a) {
    for (long i = 0; i < a->n_datos; i++)
        disco_liberar(d, a->datos[i]);
    for (long i = 0; i < a->n_indices; i++)
        disco_liberar(d, a->indices[i]);

    a->activo = 0;
    t->activos--;
}

Acceso localizar(const Disco *d, Mecanismo m, const Archivo *a, long posicion) {
    long b = disco_bytes_bloque(d);
    Acceso r;

    if (m == CONTIGUA) {
        r.bloque_logico = posicion / b;
        r.bloque_fisico = a->inicio + r.bloque_logico;
        r.accesos = 1;                     /* se calcula directo, un solo acceso */
    } else if (m == ENLAZADA) {
        r.bloque_logico = posicion / (b - PUNTERO_BYTES);
        r.bloque_fisico = a->datos[r.bloque_logico];
        r.accesos = (int)r.bloque_logico + 1;   /* hay que recorrer la cadena desde el principio */
    } else {
        r.bloque_logico = posicion / b;
        r.bloque_fisico = a->datos[r.bloque_logico];

        long indice = r.bloque_logico / (punteros_por_bloque(d) - 1);   /* en cuál índice está el puntero */
        if (indice > a->n_indices - 1)
            indice = a->n_indices - 1;
        r.accesos = (int)indice + 2;       /* los índices que se recorren + el bloque de datos */
    }
    return r;
}

const char *resultado_nombre(Resultado r) {
    switch (r) {
        case ASIGNADO:    return "asignado";
        case SIN_ESPACIO: return "sin espacio";
        case FRAGMENTADO: return "fragmentación externa";
    }
    return "?";
}
