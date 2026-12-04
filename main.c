#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "disco/disco.h"
#include "entrada/entrada.h"
#include "simulacion/simulacion.h"

static volatile sig_atomic_t parar = 0;

/* el handler solo levanta la bandera, el bucle se encarga del resto */
static void manejar_sigint(int sig) {
    (void)sig;
    parar = 1;
}

int main(void) {
    Parametros p;
    if (entrada_leer(&p, stdin) != 0) {
        fprintf(stderr, "\nNo se pudieron leer los parámetros\n");
        return 1;
    }

    Disco disco;
    if (disco_iniciar(&disco, p.disco_mb, p.bloque_kb) != 0)
        return 1;

    printf("\nDisco de %ld MB dividido en %ld bloques de %d KB (asignación %s)\n",
           disco.mb, disco.num_bloques, disco.bloque_kb, mecanismo_nombre(p.mecanismo));
    printf("Archivos de %ld a %ld KB\n", p.min_kb, p.max_kb);

    /* VELOCIDAD acelera el reloj (VELOCIDAD=10 va 10 veces más rápido) y SEMILLA repite una corrida */
    const char *vel = getenv("VELOCIDAD");
    const char *sem = getenv("SEMILLA");

    Opciones o = {
        .mecanismo = p.mecanismo,
        .min_kb = p.min_kb,
        .max_kb = p.max_kb,
        .semilla = sem ? (unsigned int)strtoul(sem, NULL, 10) : (unsigned int)time(NULL),
        .velocidad = vel ? strtod(vel, NULL) : 1.0,
        .parar = &parar,
        .salida = stdout,
    };

    struct sigaction sa = { 0 };
    sa.sa_handler = manejar_sigint;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);

    TablaArchivos tabla;
    tabla_iniciar(&tabla);

    printf("\nSimulación iniciada (Ctrl+C para terminar)\n\n");
    Estadisticas est;
    simular(&disco, &tabla, &o, &est);
    mostrar_estadisticas(stdout, &disco, &tabla, &o, &est);

    tabla_destruir(&tabla);
    disco_destruir(&disco);
    return 0;
}
