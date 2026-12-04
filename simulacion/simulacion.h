#ifndef SIMULACION_H
#define SIMULACION_H

#include <signal.h>
#include <stdio.h>
#include "../disco/disco.h"
#include "../archivos/archivo.h"
#include "../asignacion/asignacion.h"

typedef enum {
    FIN_SIN_ESPACIO,
    FIN_FRAGMENTACION,
    FIN_INTERRUMPIDO,   /* Ctrl+C */
    FIN_LIMITE          /* solo para las pruebas */
} MotivoFin;

typedef struct {
    Mecanismo mecanismo;
    long min_kb, max_kb;          /* rango de tamaños de los archivos */
    unsigned int semilla;
    double velocidad;             /* 1 = tiempo real, 10 = 10 veces más rápido, 0 = sin esperas */
    long limite_segundos;         /* 0 = sin límite (solo se usa en las pruebas) */
    volatile sig_atomic_t *parar; /* se pone en 1 con Ctrl+C, puede ser NULL */
    FILE *salida;
} Opciones;

typedef struct {
    long segundos;                /* tiempo simulado */
    MotivoFin motivo;
    long n_accesos;               /* accesos simulados a posiciones de archivos */
    long accesos_total;           /* suma de los accesos a bloques que costaron */
    double frag_max;              /* fragmentación externa: máxima y promedio de las muestras */
    double frag_suma;
    long frag_muestras;
} Estadisticas;

/* Corre la simulación hasta que no quepa un archivo (o hasta Ctrl+C) */
void simular(Disco *d, TablaArchivos *t, const Opciones *o, Estadisticas *e);

void mostrar_estadisticas(FILE *out, const Disco *d, const TablaArchivos *t,
                          const Opciones *o, const Estadisticas *e);

#endif
