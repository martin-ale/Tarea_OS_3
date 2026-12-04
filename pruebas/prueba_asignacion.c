/* Prueba de las tres asignaciones: espacio usado, ubicación de los bloques y accesos. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include "../asignacion/asignacion.h"

static int fallas = 0;
#define VERIFICAR(cond, msg) do { if (!(cond)) { printf("FALLA: %s\n", msg); fallas++; } } while (0)

/* cada bloque ocupado tiene que pertenecer a un archivo activo, y viceversa */
static int disco_consistente(const Disco *d, const TablaArchivos *t) {
    long usados = 0;
    for (int i = 0; i < t->cantidad; i++) {
        const Archivo *a = t->lista[i];
        if (!a->activo) continue;
        for (long j = 0; j < a->n_datos; j++)
            if (d->dueno[a->datos[j]] != a->id) return 0;
        for (long j = 0; j < a->n_indices; j++)
            if (d->dueno[a->indices[j]] != a->id) return 0;
        usados += archivo_bloques(a);
    }
    return usados == d->num_bloques - d->libres;
}

static void prueba_contigua(void) {
    Disco d; TablaArchivos t; Archivo *a, *b, *c;
    disco_iniciar(&d, 1, 4);              /* 256 bloques de 4 KB */
    tabla_iniciar(&t);

    VERIFICAR(asignar(&d, &t, CONTIGUA, 10 * 1024, &a) == ASIGNADO, "contigua: 10 KB");
    VERIFICAR(a->n_datos == 3 && a->inicio == 0 && a->n_indices == 0, "10 KB = 3 bloques desde el 0");
    VERIFICAR(asignar(&d, &t, CONTIGUA, 8 * 1024, &b) == ASIGNADO && b->inicio == 3, "el segundo sigue pegado al primero");

    Acceso r = localizar(&d, CONTIGUA, b, 5000);
    VERIFICAR(r.bloque_logico == 1 && r.bloque_fisico == 4 && r.accesos == 1, "contigua: un solo acceso");

    liberar_archivo(&d, &t, a);
    VERIFICAR(d.libres == 256 - 2 && t.activos == 1, "liberar devuelve los bloques");
    VERIFICAR(asignar(&d, &t, CONTIGUA, 4 * 1024, &c) == ASIGNADO && c->inicio == 0, "reusa el hueco del primero (first-fit)");
    VERIFICAR(disco_consistente(&d, &t), "contigua: disco consistente");

    VERIFICAR(asignar(&d, &t, CONTIGUA, 2 * 1024 * 1024, &a) == SIN_ESPACIO, "archivo más grande que el disco");
    VERIFICAR(d.libres == 256 - 3, "si falla no toca el disco");
    tabla_destruir(&t); disco_destruir(&d);

    /* fragmentación externa: queda espacio pero no seguido */
    disco_iniciar(&d, 1, 4);
    tabla_iniciar(&t);
    Archivo *chicos[256];
    for (int i = 0; i < 256; i++) asignar(&d, &t, CONTIGUA, 4 * 1024, &chicos[i]);
    for (int i = 0; i < 256; i += 2) liberar_archivo(&d, &t, chicos[i]);   /* huecos de 1 bloque */
    VERIFICAR(asignar(&d, &t, CONTIGUA, 8 * 1024, &a) == FRAGMENTADO, "libres pero no seguidos = fragmentación");
    VERIFICAR(disco_fragmentacion(&d) > 90.0, "la fragmentación externa se nota");
    tabla_destruir(&t); disco_destruir(&d);
}

static void prueba_enlazada(void) {
    Disco d; TablaArchivos t; Archivo *a;
    disco_iniciar(&d, 1, 4);
    tabla_iniciar(&t);

    /* cada bloque guarda 4096 - 4 = 4092 bytes de datos */
    asignar(&d, &t, ENLAZADA, 4092, &a);
    VERIFICAR(a->n_datos == 1, "4092 bytes caben en 1 bloque");
    asignar(&d, &t, ENLAZADA, 4093, &a);
    VERIFICAR(a->n_datos == 2, "4093 bytes ya necesitan 2 bloques");
    asignar(&d, &t, ENLAZADA, 8 * 1024, &a);
    VERIFICAR(a->n_datos == 3, "8 KB necesitan 3 bloques por los punteros");

    Acceso r = localizar(&d, ENLAZADA, a, 4092);
    VERIFICAR(r.bloque_logico == 1 && r.accesos == 2, "enlazada: el 2º bloque cuesta 2 accesos");
    r = localizar(&d, ENLAZADA, a, 8 * 1024 - 1);
    VERIFICAR(r.bloque_logico == 2 && r.bloque_fisico == a->datos[2] && r.accesos == 3, "enlazada: el 3º bloque cuesta 3 accesos");
    tabla_destruir(&t); disco_destruir(&d);

    /* los bloques no tienen que estar seguidos: sirve con espacio fragmentado */
    disco_iniciar(&d, 1, 4);
    tabla_iniciar(&t);
    Archivo *chicos[256];
    for (int i = 0; i < 256; i++) asignar(&d, &t, ENLAZADA, 1000, &chicos[i]);
    for (int i = 0; i < 256; i += 2) liberar_archivo(&d, &t, chicos[i]);
    VERIFICAR(asignar(&d, &t, ENLAZADA, 20 * 1024, &a) == ASIGNADO, "enlazada usa bloques sueltos");
    VERIFICAR(disco_consistente(&d, &t), "enlazada: disco consistente");
    tabla_destruir(&t); disco_destruir(&d);
}

static void prueba_indexada(void) {
    Disco d; TablaArchivos t; Archivo *a;
    disco_iniciar(&d, 2, 1);              /* 2048 bloques de 1 KB: 256 punteros por índice */
    tabla_iniciar(&t);

    asignar(&d, &t, INDEXADA, 10 * 1024, &a);
    VERIFICAR(a->n_datos == 10 && a->n_indices == 1, "10 KB = 10 datos + 1 índice");
    Acceso r = localizar(&d, INDEXADA, a, 3000);
    VERIFICAR(r.bloque_logico == 2 && r.bloque_fisico == a->datos[2] && r.accesos == 2, "indexada: índice + dato = 2 accesos");

    asignar(&d, &t, INDEXADA, 256 * 1024, &a);
    VERIFICAR(a->n_datos == 256 && a->n_indices == 1, "256 datos caben en un solo índice");
    asignar(&d, &t, INDEXADA, 257 * 1024, &a);
    VERIFICAR(a->n_datos == 257 && a->n_indices == 2, "257 datos necesitan 2 índices");

    r = localizar(&d, INDEXADA, a, 10 * 1024);
    VERIFICAR(r.accesos == 2, "un dato del primer índice cuesta 2 accesos");
    r = localizar(&d, INDEXADA, a, 256 * 1024 + 10);
    VERIFICAR(r.bloque_logico == 256 && r.accesos == 3, "un dato del segundo índice cuesta 3 accesos");
    VERIFICAR(disco_consistente(&d, &t), "indexada: disco consistente");

    /* sin espacio para datos + índices: no ocupa nada */
    long libres = d.libres;
    VERIFICAR(asignar(&d, &t, INDEXADA, (libres) * 1024, &a) == SIN_ESPACIO, "los índices también ocupan espacio");
    VERIFICAR(d.libres == libres, "si falla no toca el disco");
    tabla_destruir(&t); disco_destruir(&d);
}

static void prueba_tabla(void) {
    TablaArchivos t; unsigned int semilla = 1;
    Disco d; Archivo *a, *b;
    disco_iniciar(&d, 1, 4);
    tabla_iniciar(&t);
    VERIFICAR(tabla_activo_aleatorio(&t, &semilla) == NULL, "sin archivos no hay ninguno que elegir");
    asignar(&d, &t, CONTIGUA, 4096, &a);
    asignar(&d, &t, CONTIGUA, 4096, &b);
    liberar_archivo(&d, &t, a);
    int solo_activos = 1;
    for (int i = 0; i < 50; i++)
        if (tabla_activo_aleatorio(&t, &semilla) != b) solo_activos = 0;
    VERIFICAR(solo_activos, "solo elige archivos activos");
    tabla_destruir(&t); disco_destruir(&d);
}

/* crea y elimina archivos al azar y revisa que el disco siempre quede consistente */
static void prueba_aleatoria(Mecanismo m) {
    Disco d; TablaArchivos t; unsigned int semilla = 7;
    disco_iniciar(&d, 4, 1);
    tabla_iniciar(&t);
    int ok = 1;
    for (int i = 0; i < 2000 && ok; i++) {
        if (rand_r(&semilla) % 3 != 0) {
            Archivo *a;
            asignar(&d, &t, m, (1 + rand_r(&semilla) % 60) * 1024L, &a);
        } else {
            Archivo *a = tabla_activo_aleatorio(&t, &semilla);
            if (a) liberar_archivo(&d, &t, a);
        }
        ok = disco_consistente(&d, &t);
    }
    VERIFICAR(ok, "disco consistente después de miles de operaciones");
    tabla_destruir(&t); disco_destruir(&d);
}

int main(void) {
    prueba_contigua();
    prueba_enlazada();
    prueba_indexada();
    prueba_tabla();
    prueba_aleatoria(CONTIGUA);
    prueba_aleatoria(ENLAZADA);
    prueba_aleatoria(INDEXADA);

    printf(fallas ? "\n%d prueba(s) fallaron\n" : "\nTodas las pruebas de asignacion pasaron\n", fallas);
    return fallas != 0;
}
