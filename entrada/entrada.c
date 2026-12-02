#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "entrada.h"

/* lee una línea sin el salto de línea ni espacios al final */
static int leer_linea(FILE *in, char *buf, size_t n) {
    if (fgets(buf, (int)n, in) == NULL)
        return -1;
    size_t largo = strcspn(buf, "\r\n");
    while (largo > 0 && isspace((unsigned char)buf[largo - 1])) largo--;
    buf[largo] = '\0';
    return 0;
}

static int pedir_entero(FILE *in, const char *pregunta, long min, long max, long *salida) {
    char linea[64];
    for (;;) {
        printf("%s", pregunta);
        fflush(stdout);
        if (leer_linea(in, linea, sizeof linea) != 0)
            return -1;

        char *fin;
        errno = 0;
        long v = strtol(linea, &fin, 10);
        if (fin == linea || *fin != '\0' || errno != 0) {
            printf("  Tiene que ser un número entero.\n");
            continue;
        }
        if (v < min || v > max) {
            printf("  Tiene que estar entre %ld y %ld.\n", min, max);
            continue;
        }
        *salida = v;
        return 0;
    }
}

/* acepta el nombre (en cualquier mayúscula/minúscula) o el número */
static int leer_mecanismo(FILE *in, Mecanismo *m) {
    char linea[64];
    for (;;) {
        printf("Mecanismo de asignación (contigua, enlazada o indexada): ");
        fflush(stdout);
        if (leer_linea(in, linea, sizeof linea) != 0)
            return -1;

        for (char *c = linea; *c; c++)
            *c = (char)tolower((unsigned char)*c);

        if (!strcmp(linea, "contigua") || !strcmp(linea, "1")) { *m = CONTIGUA; return 0; }
        if (!strcmp(linea, "enlazada") || !strcmp(linea, "2")) { *m = ENLAZADA; return 0; }
        if (!strcmp(linea, "indexada") || !strcmp(linea, "3")) { *m = INDEXADA; return 0; }
        printf("  Opciones válidas: contigua, enlazada o indexada.\n");
    }
}

int entrada_leer(Parametros *p, FILE *in) {
    long v;

    if (pedir_entero(in, "Tamaño del disco (MB): ", 1, 1048576, &v) != 0) return -1;
    p->disco_mb = v;

    long max_bloque = p->disco_mb * 1024 < 1024 ? p->disco_mb * 1024 : 1024;
    if (pedir_entero(in, "Tamaño de cada bloque (KB): ", 1, max_bloque, &v) != 0) return -1;
    p->bloque_kb = (int)v;

    if (leer_mecanismo(in, &p->mecanismo) != 0) return -1;

    long disco_kb = p->disco_mb * 1024;
    if (pedir_entero(in, "Tamaño mínimo de los archivos (KB): ", 1, disco_kb, &p->min_kb) != 0) return -1;
    if (pedir_entero(in, "Tamaño máximo de los archivos (KB): ", p->min_kb, disco_kb, &p->max_kb) != 0) return -1;
    return 0;
}
