#include <stdio.h>
#include <stdlib.h>
#include "disco.h"

int disco_iniciar(Disco *d, long mb, int bloque_kb) {
    if (mb <= 0 || bloque_kb <= 0) {
        fprintf(stderr, "disco: el tamaño del disco y del bloque deben ser positivos\n");
        return -1;
    }

    long bloques = mb * 1024 / bloque_kb;
    if (bloques < 1) {
        fprintf(stderr, "disco: el bloque es más grande que el disco\n");
        return -1;
    }
    if (bloques > MAX_BLOQUES) {
        fprintf(stderr, "disco: son demasiados bloques (%ld, el máximo es %ld)\n", bloques, MAX_BLOQUES);
        return -1;
    }

    d->dueno = malloc((size_t)bloques * sizeof(int));
    if (d->dueno == NULL) {
        fprintf(stderr, "disco: sin memoria\n");
        return -1;
    }

    d->mb = mb;
    d->bloque_kb = bloque_kb;
    d->num_bloques = bloques;
    d->libres = bloques;
    for (long i = 0; i < bloques; i++)
        d->dueno[i] = LIBRE;
    return 0;
}

void disco_destruir(Disco *d) {
    free(d->dueno);
    d->dueno = NULL;
}

long disco_bytes_bloque(const Disco *d) {
    return (long)d->bloque_kb * 1024;
}

void disco_ocupar(Disco *d, long bloque, int id_archivo) {
    d->dueno[bloque] = id_archivo;
    d->libres--;
}

void disco_liberar(Disco *d, long bloque) {
    d->dueno[bloque] = LIBRE;
    d->libres++;
}

long disco_buscar_hueco(const Disco *d, long n) {
    long seguidos = 0;
    for (long i = 0; i < d->num_bloques; i++) {
        if (d->dueno[i] == LIBRE) {
            seguidos++;
            if (seguidos == n)
                return i - n + 1;
        } else {
            seguidos = 0;
        }
    }
    return -1;
}

long disco_mayor_hueco(const Disco *d) {
    long mayor = 0, seguidos = 0;
    for (long i = 0; i < d->num_bloques; i++) {
        if (d->dueno[i] == LIBRE) {
            seguidos++;
            if (seguidos > mayor) mayor = seguidos;
        } else {
            seguidos = 0;
        }
    }
    return mayor;
}

double disco_fragmentacion(const Disco *d) {
    if (d->libres == 0)
        return 0.0;
    return 100.0 * (double)(d->libres - disco_mayor_hueco(d)) / (double)d->libres;
}

const char *mecanismo_nombre(Mecanismo m) {
    switch (m) {
        case CONTIGUA: return "contigua";
        case ENLAZADA: return "enlazada";
        case INDEXADA: return "indexada";
    }
    return "?";
}
