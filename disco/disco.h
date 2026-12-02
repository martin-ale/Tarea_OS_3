#ifndef DISCO_H
#define DISCO_H

#define LIBRE (-1)
#define MAX_BLOQUES 10000000L   /* para no pedir memoria de más */

typedef enum { CONTIGUA = 1, ENLAZADA = 2, INDEXADA = 3 } Mecanismo;

typedef struct {
    long mb;            /* tamaño del disco en MB */
    int  bloque_kb;     /* tamaño de cada bloque en KB */
    long num_bloques;
    int *dueno;         /* por bloque: id del archivo que lo usa, o LIBRE */
    long libres;
} Disco;

int  disco_iniciar (Disco *d, long mb, int bloque_kb);   /* 0 ok, -1 error */
void disco_destruir(Disco *d);

long disco_bytes_bloque(const Disco *d);
void disco_ocupar (Disco *d, long bloque, int id_archivo);
void disco_liberar(Disco *d, long bloque);

/* primer hueco de n bloques libres seguidos (first-fit), -1 si no hay */
long disco_buscar_hueco(const Disco *d, long n);
long disco_mayor_hueco (const Disco *d);

/* % de bloques libres que no sirven para una asignación contigua grande */
double disco_fragmentacion(const Disco *d);

const char *mecanismo_nombre(Mecanismo m);

#endif
