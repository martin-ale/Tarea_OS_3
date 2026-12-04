/* Prueba del simulador: cuándo ocurren los eventos, cómo termina y las estadísticas. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include "../simulacion/simulacion.h"

static int fallas = 0;
#define VERIFICAR(cond, msg) do { if (!(cond)) { printf("FALLA: %s\n", msg); fallas++; } } while (0)

static FILE *nada;

/* corre una simulación sin esperas y deja los resultados en e */
static void correr(Mecanismo m, long disco_mb, int bloque_kb, long min_kb, long max_kb,
                   long limite, unsigned int semilla, Estadisticas *e, TablaArchivos *t) {
    Disco d;
    disco_iniciar(&d, disco_mb, bloque_kb);
    tabla_iniciar(t);
    Opciones o = { .mecanismo = m, .min_kb = min_kb, .max_kb = max_kb, .semilla = semilla,
                   .velocidad = 0, .limite_segundos = limite, .salida = nada };
    simular(&d, t, &o, e);
    disco_destruir(&d);
}

int main(void) {
    nada = fopen("/dev/null", "w");
    Estadisticas e;
    TablaArchivos t;
    Mecanismo todos[] = { CONTIGUA, ENLAZADA, INDEXADA };

    for (int i = 0; i < 3; i++) {
        Mecanismo m = todos[i];

        /* disco grande y archivos chicos: nunca se llena, así se ven los tiempos */
        correr(m, 100, 4, 1, 2, 34, 1, &e, &t);
        VERIFICAR(t.cantidad == 17, "hasta el segundo 34 se crean 17 archivos (uno cada 2 s)");
        VERIFICAR(t.cantidad - t.activos == 0 && e.n_accesos == 0, "antes del 35 no se elimina ni se accede a nada");
        tabla_destruir(&t);

        correr(m, 100, 4, 1, 2, 36, 1, &e, &t);
        VERIFICAR(t.cantidad - t.activos == 1 && e.n_accesos == 1, "el primer evento ocurre en el segundo 35");
        tabla_destruir(&t);

        correr(m, 100, 4, 1, 2, 60, 1, &e, &t);
        VERIFICAR(t.cantidad == 30, "30 archivos creados en 60 s");
        VERIFICAR(t.cantidad - t.activos == 6 && e.n_accesos == 6, "eventos en 35, 40, 45, 50, 55 y 60");
        VERIFICAR(e.frag_muestras == 6 && e.frag_max >= 0.0, "se registra la fragmentación en cada evento");
        VERIFICAR(e.motivo == FIN_LIMITE && e.segundos == 60, "termina en el límite de tiempo");
        if (m == CONTIGUA)
            VERIFICAR(e.accesos_total == e.n_accesos, "contigua siempre cuesta 1 acceso");
        else
            VERIFICAR(e.accesos_total >= e.n_accesos, "enlazada e indexada cuestan al menos 1 acceso");
        tabla_destruir(&t);

        /* disco chico y archivos grandes: se llena antes de los 35 s y termina */
        correr(m, 1, 4, 200, 400, 0, 2, &e, &t);
        VERIFICAR(e.motivo == FIN_SIN_ESPACIO, "sin archivos que borrar, el disco se llena");
        VERIFICAR(e.segundos < 35 && t.cantidad - t.activos == 0, "se llenó antes de que empezaran los eventos");
        tabla_destruir(&t);

        /* archivos medianos: se llena después de varios eventos */
        correr(m, 1, 4, 8, 60, 100000, 3, &e, &t);
        VERIFICAR(e.motivo == FIN_SIN_ESPACIO || e.motivo == FIN_FRAGMENTACION, "la simulación termina sola cuando no cabe un archivo");
        VERIFICAR(e.segundos > 35 && e.n_accesos > 0, "alcanzó a tener eventos");
        if (m != CONTIGUA)
            VERIFICAR(e.motivo == FIN_SIN_ESPACIO, "solo contigua termina por fragmentación");
        VERIFICAR(t.cantidad - t.activos >= 1, "hubo archivos eliminados");
        tabla_destruir(&t);
    }

    /* la misma semilla repite la misma corrida */
    Estadisticas e2; TablaArchivos t2;
    correr(CONTIGUA, 1, 4, 8, 60, 100000, 5, &e, &t);
    correr(CONTIGUA, 1, 4, 8, 60, 100000, 5, &e2, &t2);
    VERIFICAR(e.segundos == e2.segundos && t.cantidad == t2.cantidad && e.accesos_total == e2.accesos_total,
              "misma semilla, mismo resultado");
    tabla_destruir(&t); tabla_destruir(&t2);

    /* Ctrl+C antes de empezar */
    Disco d; TablaArchivos t3; volatile sig_atomic_t parar = 1;
    disco_iniciar(&d, 1, 4);
    tabla_iniciar(&t3);
    Opciones o = { .mecanismo = CONTIGUA, .min_kb = 1, .max_kb = 2, .semilla = 1, .velocidad = 0,
                   .parar = &parar, .salida = nada };
    simular(&d, &t3, &o, &e);
    VERIFICAR(e.motivo == FIN_INTERRUMPIDO && t3.cantidad == 0, "con Ctrl+C se corta sin crear nada");
    tabla_destruir(&t3); disco_destruir(&d);

    fclose(nada);
    printf(fallas ? "\n%d prueba(s) fallaron\n" : "\nTodas las pruebas de simulador pasaron\n", fallas);
    return fallas != 0;
}
