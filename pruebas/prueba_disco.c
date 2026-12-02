/* Prueba del disco: bloques libres/ocupados, huecos y fragmentación. */
#include <stdio.h>
#include "../disco/disco.h"

static int fallas = 0;
#define VERIFICAR(cond, msg) do { if (!(cond)) { printf("FALLA: %s\n", msg); fallas++; } } while (0)

int main(void) {
    Disco d;

    /* 1. un disco de 1 MB con bloques de 4 KB tiene 256 bloques */
    VERIFICAR(disco_iniciar(&d, 1, 4) == 0, "debería iniciar");
    VERIFICAR(d.num_bloques == 256 && d.libres == 256, "256 bloques libres al inicio");
    VERIFICAR(disco_bytes_bloque(&d) == 4096, "bloque de 4 KB = 4096 bytes");
    VERIFICAR(disco_mayor_hueco(&d) == 256 && disco_fragmentacion(&d) == 0.0, "disco vacío sin fragmentación");

    /* 2. ocupar y liberar */
    disco_ocupar(&d, 10, 1);
    VERIFICAR(d.libres == 255 && d.dueno[10] == 1, "ocupar baja los libres y anota el dueño");
    disco_liberar(&d, 10);
    VERIFICAR(d.libres == 256 && d.dueno[10] == LIBRE, "liberar vuelve a dejarlo libre");

    /* 3. first-fit: busca el primer hueco que alcance */
    for (long i = 0; i < 256; i++) disco_ocupar(&d, i, 1);
    for (long i = 5; i < 8; i++)    disco_liberar(&d, i);      /* hueco de 3 en el 5 */
    for (long i = 100; i < 110; i++) disco_liberar(&d, i);     /* hueco de 10 en el 100 */
    VERIFICAR(disco_buscar_hueco(&d, 2) == 5, "el hueco de 2 cabe en el primero");
    VERIFICAR(disco_buscar_hueco(&d, 3) == 5, "el hueco de 3 calza justo en el primero");
    VERIFICAR(disco_buscar_hueco(&d, 4) == 100, "el hueco de 4 solo cabe en el segundo");
    VERIFICAR(disco_buscar_hueco(&d, 11) == -1, "no hay hueco de 11");
    VERIFICAR(disco_mayor_hueco(&d) == 10, "el mayor hueco es de 10");

    /* 4. fragmentación: 13 libres, el mayor hueco es 10 -> 3/13 */
    double frag = disco_fragmentacion(&d);
    VERIFICAR(frag > 23.0 && frag < 23.2, "fragmentación de 3/13 = 23.07%");

    /* 5. disco lleno: sin libres no hay fragmentación */
    for (long i = 0; i < 256; i++) if (d.dueno[i] == LIBRE) disco_ocupar(&d, i, 2);
    VERIFICAR(d.libres == 0 && disco_fragmentacion(&d) == 0.0, "disco lleno");
    VERIFICAR(disco_buscar_hueco(&d, 1) == -1, "disco lleno no tiene huecos");
    disco_destruir(&d);

    /* 6. parámetros inválidos */
    VERIFICAR(disco_iniciar(&d, 0, 4) == -1, "disco de 0 MB debe fallar");
    VERIFICAR(disco_iniciar(&d, 1, 0) == -1, "bloque de 0 KB debe fallar");
    VERIFICAR(disco_iniciar(&d, 1, 2048) == -1, "bloque más grande que el disco debe fallar");
    VERIFICAR(disco_iniciar(&d, 100000, 1) == -1, "demasiados bloques debe fallar");

    printf(fallas ? "\n%d prueba(s) fallaron\n" : "\nTodas las pruebas de disco pasaron\n", fallas);
    return fallas != 0;
}
