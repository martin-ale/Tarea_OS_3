/* Prueba de la entrada: valores válidos, nombres del mecanismo y reintentos. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include "../entrada/entrada.h"

static int fallas = 0;
#define VERIFICAR(cond, msg) do { if (!(cond)) { printf("FALLA: %s\n", msg); fallas++; } } while (0)

/* simula que el usuario escribe 'texto' */
static int leer(Parametros *p, const char *texto) {
    FILE *f = fmemopen((void *)texto, strlen(texto), "r");
    int r = entrada_leer(p, f);
    fclose(f);
    return r;
}

int main(void) {
    Parametros p;

    VERIFICAR(leer(&p, "100\n4\ncontigua\n8\n64\n") == 0, "entrada válida");
    VERIFICAR(p.disco_mb == 100 && p.bloque_kb == 4 && p.mecanismo == CONTIGUA, "disco, bloque y mecanismo");
    VERIFICAR(p.min_kb == 8 && p.max_kb == 64, "rango de tamaños");

    VERIFICAR(leer(&p, "10\n4\nENLAZADA\n1\n1\n") == 0 && p.mecanismo == ENLAZADA, "mecanismo en mayúsculas");
    VERIFICAR(leer(&p, "10\n4\n3\n1\n5\n") == 0 && p.mecanismo == INDEXADA, "mecanismo por número");

    /* valores malos: pide de nuevo hasta que sea válido */
    VERIFICAR(leer(&p, "abc\n-5\n0\n20\n4\n") == -1, "entrada incompleta debe fallar");
    VERIFICAR(leer(&p, "abc\n-5\n20\n99999\n4\nxxx\nindexada\n0\n3\n2\n8\n") == 0, "reintenta hasta tener valores válidos");
    VERIFICAR(p.disco_mb == 20 && p.bloque_kb == 4 && p.mecanismo == INDEXADA, "toma los valores corregidos");
    VERIFICAR(p.min_kb == 3 && p.max_kb == 8, "el máximo no puede ser menor que el mínimo");

    /* sin entrada */
    VERIFICAR(leer(&p, "") == -1, "entrada vacía debe fallar");
    VERIFICAR(leer(&p, "100\n4\n") == -1, "entrada cortada debe fallar");

    printf(fallas ? "\n%d prueba(s) fallaron\n" : "\nTodas las pruebas de entrada pasaron\n", fallas);
    return fallas != 0;
}
