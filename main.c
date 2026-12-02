#include <stdio.h>
#include "disco/disco.h"
#include "entrada/entrada.h"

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

    disco_destruir(&disco);
    return 0;
}
