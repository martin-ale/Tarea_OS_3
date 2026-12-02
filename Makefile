CC = gcc
CFLAGS = -Wall -Wextra -std=c17 -g

FUENTES = main.c disco/disco.c entrada/entrada.c

simulador: $(FUENTES)
	$(CC) $(CFLAGS) -o simulador $(FUENTES)

prueba_disco: pruebas/prueba_disco.c disco/disco.c
	$(CC) $(CFLAGS) -o prueba_disco pruebas/prueba_disco.c disco/disco.c
	./prueba_disco | tail -2

prueba_entrada: pruebas/prueba_entrada.c entrada/entrada.c disco/disco.c
	$(CC) $(CFLAGS) -o prueba_entrada pruebas/prueba_entrada.c entrada/entrada.c disco/disco.c
	./prueba_entrada | tail -2

.PHONY: pruebas clean
pruebas: prueba_disco prueba_entrada

clean:
	rm -f simulador prueba_disco prueba_entrada
