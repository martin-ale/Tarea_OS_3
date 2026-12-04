#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "simulacion.h"

#define CADA_CREACION   2    /* se crea un archivo cada 2 segundos */
#define INICIO_EVENTOS  30   /* los eventos empiezan después de los 30 segundos */
#define CADA_EVENTO     5    /* y ocurren cada 5 segundos (el primero cae en el 35) */
#define MAX_MOSTRAR     6    /* cuántos bloques se listan por archivo */
#define MAPA_MAX        256  /* el mapa del disco solo se dibuja si es chico */

static void esperar_segundo(double velocidad) {
    if (velocidad <= 0)
        return;
    double ns = 1e9 / velocidad;
    time_t seg = (time_t)(ns / 1e9);
    struct timespec ts = { seg, (long)(ns - (double)seg * 1e9) };
    nanosleep(&ts, NULL);
}

static int hay_que_parar(const Opciones *o) {
    return o->parar != NULL && *o->parar;
}

/* ---------- Lo que se muestra en pantalla ---------- */

static void describir_bloques(const Archivo *a, Mecanismo m, char *buf, size_t n) {
    size_t pos = 0;

    if (m == CONTIGUA) {
        if (a->n_datos == 1)
            snprintf(buf, n, "bloque %ld", a->inicio);
        else
            snprintf(buf, n, "bloques %ld-%ld", a->inicio, a->inicio + a->n_datos - 1);
        return;
    }

    if (m == INDEXADA) {
        pos += (size_t)snprintf(buf + pos, n - pos, "índice:");
        for (long i = 0; i < a->n_indices && i < MAX_MOSTRAR; i++)
            pos += (size_t)snprintf(buf + pos, n - pos, " %ld", a->indices[i]);
        if (a->n_indices > MAX_MOSTRAR)
            pos += (size_t)snprintf(buf + pos, n - pos, " ...");
        pos += (size_t)snprintf(buf + pos, n - pos, " | datos:");
    } else {
        pos += (size_t)snprintf(buf + pos, n - pos, "bloques:");
    }

    for (long i = 0; i < a->n_datos && i < MAX_MOSTRAR; i++)
        pos += (size_t)snprintf(buf + pos, n - pos, m == ENLAZADA && i > 0 ? " -> %ld" : " %ld", a->datos[i]);
    if (a->n_datos > MAX_MOSTRAR)
        snprintf(buf + pos, n - pos, "%s ...", m == ENLAZADA ? " ->" : ",");
}

/* un carácter por bloque: . libre, una letra por archivo */
static void mostrar_mapa(FILE *out, const Disco *d) {
    static const char letras[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    if (d->num_bloques > MAPA_MAX)
        return;

    fprintf(out, "         Mapa del disco (. = libre, cada letra es un archivo):\n");
    for (long i = 0; i < d->num_bloques; i++) {
        if (i % 64 == 0)
            fprintf(out, "         ");
        fputc(d->dueno[i] == LIBRE ? '.' : letras[(d->dueno[i] - 1) % 62], out);
        if (i % 64 == 63 || i == d->num_bloques - 1)
            fputc('\n', out);
    }
}

static double uso_disco(const Disco *d) {
    return 100.0 * (double)(d->num_bloques - d->libres) / (double)d->num_bloques;
}

/* ---------- Eventos ---------- */

/* Retorna 0 si no se pudo crear (y la simulación termina) */
static int crear_archivo(Disco *d, TablaArchivos *t, const Opciones *o, Estadisticas *e,
                         unsigned int *semilla, long seg) {
    long kb = o->min_kb + (long)(rand_r(semilla) % (unsigned int)(o->max_kb - o->min_kb + 1));
    Archivo *a;
    Resultado r = asignar(d, t, o->mecanismo, kb * 1024, &a);

    if (r != ASIGNADO) {
        fprintf(o->salida, "[t=%3lds] No se pudo crear un archivo de %ld KB: %s\n", seg, kb, resultado_nombre(r));
        e->motivo = (r == FRAGMENTADO) ? FIN_FRAGMENTACION : FIN_SIN_ESPACIO;
        return 0;
    }

    char bloques[256];
    describir_bloques(a, o->mecanismo, bloques, sizeof bloques);
    fprintf(o->salida, "[t=%3lds] CREA archivo_%d (%ld KB) -> %ld bloques (%s)\n",
            seg, a->id, kb, archivo_bloques(a), bloques);
    return 1;
}

static void eliminar_y_acceder(Disco *d, TablaArchivos *t, const Opciones *o, Estadisticas *e,
                               unsigned int *semilla, long seg) {
    FILE *out = o->salida;

    Archivo *borrar = tabla_activo_aleatorio(t, semilla);
    if (borrar != NULL) {
        long liberados = archivo_bloques(borrar);
        liberar_archivo(d, t, borrar);
        fprintf(out, "[t=%3lds] ELIMINA archivo_%d (libera %ld bloques)\n", seg, borrar->id, liberados);
    }

    Archivo *leer = tabla_activo_aleatorio(t, semilla);
    if (leer != NULL) {
        long posicion = (long)(rand_r(semilla) % (unsigned long)leer->tamano_bytes);
        Acceso r = localizar(d, o->mecanismo, leer, posicion);
        e->n_accesos++;
        e->accesos_total += r.accesos;
        fprintf(out, "[t=%3lds] ACCESO archivo_%d posición %ld -> bloque lógico %ld, bloque físico %ld, %d %s\n",
                seg, leer->id, posicion, r.bloque_logico, r.bloque_fisico, r.accesos,
                r.accesos == 1 ? "acceso" : "accesos");
    }

    double frag = disco_fragmentacion(d);
    e->frag_suma += frag;
    e->frag_muestras++;
    if (frag > e->frag_max)
        e->frag_max = frag;

    fprintf(out, "         Fragmentación externa: %.1f%% (libres: %ld, mayor hueco: %ld) | uso del disco: %.1f%%\n",
            frag, d->libres, disco_mayor_hueco(d), uso_disco(d));
    mostrar_mapa(out, d);
}

/* ---------- Bucle principal ---------- */

void simular(Disco *d, TablaArchivos *t, const Opciones *o, Estadisticas *e) {
    unsigned int semilla = o->semilla;
    memset(e, 0, sizeof *e);

    for (long seg = 1; ; seg++) {
        if (hay_que_parar(o)) { e->motivo = FIN_INTERRUMPIDO; break; }
        esperar_segundo(o->velocidad);
        if (hay_que_parar(o)) { e->motivo = FIN_INTERRUMPIDO; break; }
        e->segundos = seg;

        if (seg % CADA_CREACION == 0)
            if (!crear_archivo(d, t, o, e, &semilla, seg))
                break;

        if (seg > INICIO_EVENTOS && (seg - INICIO_EVENTOS) % CADA_EVENTO == 0)
            eliminar_y_acceder(d, t, o, e, &semilla, seg);

        if (o->limite_segundos > 0 && seg >= o->limite_segundos) {
            e->motivo = FIN_LIMITE;
            break;
        }
    }
}

/* ---------- Estadísticas finales ---------- */

void mostrar_estadisticas(FILE *out, const Disco *d, const TablaArchivos *t,
                          const Opciones *o, const Estadisticas *e) {
    long usados = d->num_bloques - d->libres;
    double frag_final = disco_fragmentacion(d);

    /* espacio que se va en punteros (enlazada) o en bloques índice (indexada) */
    long extra_bytes = 0;
    for (int i = 0; i < t->cantidad; i++) {
        const Archivo *a = t->lista[i];
        if (!a->activo) continue;
        if (o->mecanismo == ENLAZADA) extra_bytes += a->n_datos * PUNTERO_BYTES;
        if (o->mecanismo == INDEXADA) extra_bytes += a->n_indices * disco_bytes_bloque(d);
    }

    const char *motivo = "?";
    switch (e->motivo) {
        case FIN_SIN_ESPACIO:    motivo = "no quedaba espacio para un archivo nuevo"; break;
        case FIN_FRAGMENTACION:  motivo = "la fragmentación externa impide asignar un archivo contiguo"; break;
        case FIN_INTERRUMPIDO:   motivo = "interrumpido con Ctrl+C"; break;
        case FIN_LIMITE:         motivo = "límite de tiempo (pruebas)"; break;
    }

    fprintf(out, "\n===== Estadísticas finales =====\n");
    fprintf(out, "Mecanismo de asignación: %s\n", mecanismo_nombre(o->mecanismo));
    fprintf(out, "Motivo del término: %s\n", motivo);
    fprintf(out, "Tiempo simulado: %ld s\n", e->segundos);
    fprintf(out, "Utilización del disco: %.1f%% (%ld de %ld bloques)\n", uso_disco(d), usados, d->num_bloques);
    if (o->mecanismo != CONTIGUA)
        fprintf(out, "Espacio usado en %s: %.1f KB\n",
                o->mecanismo == ENLAZADA ? "punteros" : "bloques índice", (double)extra_bytes / 1024.0);
    fprintf(out, "Archivos creados: %d | eliminados: %d | en el disco: %d\n",
            t->cantidad, t->cantidad - t->activos, t->activos);
    fprintf(out, "Fragmentación externa: final %.1f%%", frag_final);
    if (e->frag_muestras > 0)
        fprintf(out, " | máxima %.1f%% | promedio %.1f%%", e->frag_max, e->frag_suma / (double)e->frag_muestras);
    fprintf(out, "\n");
    if (e->n_accesos > 0)
        fprintf(out, "Promedio de accesos para localizar un bloque: %.2f (sobre %ld posiciones consultadas)\n",
                (double)e->accesos_total / (double)e->n_accesos, e->n_accesos);
    else
        fprintf(out, "Promedio de accesos para localizar un bloque: sin datos (no hubo accesos simulados)\n");
}
