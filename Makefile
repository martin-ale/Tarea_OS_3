CC = gcc
CFLAGS = -Wall -Wextra -std=c17 -g

FUENTES = main.c disco/disco.c entrada/entrada.c archivos/archivo.c asignacion/asignacion.c simulacion/simulacion.c

simulador: $(FUENTES)
	$(CC) $(CFLAGS) -o simulador $(FUENTES) -lpthread

prueba_disco: pruebas/prueba_disco.c disco/disco.c
	$(CC) $(CFLAGS) -o prueba_disco pruebas/prueba_disco.c disco/disco.c
	./prueba_disco | tail -2

prueba_entrada: pruebas/prueba_entrada.c entrada/entrada.c disco/disco.c
	$(CC) $(CFLAGS) -o prueba_entrada pruebas/prueba_entrada.c entrada/entrada.c disco/disco.c
	./prueba_entrada | tail -2

prueba_asignacion: pruebas/prueba_asignacion.c asignacion/asignacion.c archivos/archivo.c disco/disco.c
	$(CC) $(CFLAGS) -o prueba_asignacion pruebas/prueba_asignacion.c asignacion/asignacion.c archivos/archivo.c disco/disco.c
	./prueba_asignacion | tail -2

prueba_simulador: pruebas/prueba_simulador.c simulacion/simulacion.c asignacion/asignacion.c archivos/archivo.c disco/disco.c
	$(CC) $(CFLAGS) -o prueba_simulador pruebas/prueba_simulador.c simulacion/simulacion.c asignacion/asignacion.c archivos/archivo.c disco/disco.c
	./prueba_simulador | tail -2

.PHONY: pruebas clean
pruebas: prueba_disco prueba_entrada prueba_asignacion prueba_simulador

clean:
	rm -f simulador prueba_disco prueba_entrada prueba_asignacion prueba_simulador
