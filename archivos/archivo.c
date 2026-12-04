#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include "archivo.h"

void tabla_iniciar(TablaArchivos *t) {
    t->lista = NULL;
    t->cantidad = 0;
    t->capacidad = 0;
    t->activos = 0;
}

void tabla_destruir(TablaArchivos *t) {
    for (int i = 0; i < t->cantidad; i++) {
        free(t->lista[i]->datos);
        free(t->lista[i]->indices);
        free(t->lista[i]);
    }
    free(t->lista);
    tabla_iniciar(t);
}

Archivo *tabla_nuevo(TablaArchivos *t) {
    if (t->cantidad == t->capacidad) {
        int nueva = t->capacidad == 0 ? 64 : t->capacidad * 2;
        Archivo **lista = realloc(t->lista, (size_t)nueva * sizeof(Archivo *));
        if (lista == NULL)
            return NULL;
        t->lista = lista;
        t->capacidad = nueva;
    }

    Archivo *a = calloc(1, sizeof(Archivo));
    if (a == NULL)
        return NULL;
    a->id = t->cantidad + 1;
    a->activo = 1;
    a->inicio = -1;

    t->lista[t->cantidad++] = a;
    t->activos++;
    return a;
}

Archivo *tabla_activo_aleatorio(const TablaArchivos *t, unsigned int *semilla) {
    if (t->activos == 0)
        return NULL;

    int k = (int)(rand_r(semilla) % (unsigned int)t->activos);   /* el k-ésimo activo */
    for (int i = 0; i < t->cantidad; i++) {
        if (t->lista[i]->activo) {
            if (k == 0)
                return t->lista[i];
            k--;
        }
    }
    return NULL;
}

long archivo_bloques(const Archivo *a) {
    return a->n_datos + a->n_indices;
}
