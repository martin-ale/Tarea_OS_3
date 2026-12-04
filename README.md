Tarea 3 "Simulador de asignación de archivos en disco"

Integrantes: -Matías Ignacio Neira Guzmán -Martín Alejandro Mondaca Labarca

Descripcion: Programa en C que simula la gestión del almacenamiento secundario de un sistema operativo. El disco se divide en bloques y se asignan archivos con uno de tres mecanismos: contigua, enlazada o indexada. Cada 2 segundos se crea un archivo de tamaño aleatorio y, pasados los 30 segundos, cada 5 segundos se elimina un archivo al azar y se simula el acceso a una posición lógica de otro. La simulación termina sola cuando no cabe un archivo nuevo y muestra estadísticas finales. Los archivos no se crean físicamente, solo se simulan.

Estructura: -main.c: lee los parámetros, arma la simulación y muestra las estadísticas.

-disco/: disco.h y disco.c. El disco dividido en bloques, con registro de libres y ocupados, búsqueda de huecos y fragmentación.

-archivos/: archivo.h y archivo.c. Los archivos creados y los bloques asociados a cada uno.

-asignacion/: asignacion.h y asignacion.c. Los tres mecanismos de asignación, la liberación y la búsqueda de bloques.

-entrada/: entrada.h y entrada.c. Lectura y validación de los parámetros.

-simulacion/: simulacion.h y simulacion.c. El reloj, los eventos periódicos y las estadísticas.

-pruebas/: pruebas automáticas de cada módulo (prueba_disco.c, prueba_entrada.c, prueba_asignacion.c, prueba_simulador.c).

Compilar: Desde la carpeta del proyecto: "make" Compila con gcc -Wall -Wextra -std=c17 y deja el ejecutable simulador. Para borrar lo compilado: make clean. El -lpthread del Makefile está solo porque lo pide la rúbrica; no usamos hilos. Se desarrolló y compiló en Debian GNU/Linux 13.

Ejecutar ./simulador

El programa pregunta por pantalla, y repite cada pregunta hasta que el valor sea válido: -Tamaño del disco (MB): entero entre 1 y 1048576. -Tamaño de cada bloque (KB): entero entre 1 y 1024 (y no puede ser más grande que el disco). -Mecanismo de asignación: contigua, enlazada o indexada (también se acepta 1, 2 o 3). -Tamaño mínimo de los archivos (KB): entero mayor a 0, hasta el tamaño del disco. -Tamaño máximo de los archivos (KB): no puede ser menor que el mínimo ni mayor que el disco.

El disco puede tener como máximo 10.000.000 de bloques.

Variables de entorno (opcionales): -VELOCIDAD: acelera el reloj de la simulación. VELOCIDAD=1 es tiempo real (valor por defecto), VELOCIDAD=4 va 4 veces más rápido y VELOCIDAD=0 corre sin esperas. Solo cambia cuánto se espera, no el resultado. -SEMILLA: número para repetir exactamente la misma corrida. Si no se indica, se usa la hora.

Ejemplo: SEMILLA=3 VELOCIDAD=4 ./simulador y luego escribir: 1, 4, contigua, 8, 60 (disco de 1 MB, bloques de 4 KB, archivos de 8 a 60 KB).

Ctrl+C termina la simulación en cualquier momento y muestra igual las estadísticas. Código de salida: 0 si la simulación terminó (o se interrumpió con Ctrl+C), 1 si no se pudieron leer los parámetros o no se pudo crear el disco.

Qué se muestra en pantalla: -CREA: cada 2 segundos, el archivo creado, su tamaño, cuántos bloques usa y cuáles. -ELIMINA: cada 5 segundos desde el segundo 35, el archivo eliminado y los bloques que libera. -ACCESO: la posición lógica consultada, el bloque lógico, el bloque físico y la cantidad de accesos que costó encontrarlo. -Fragmentación externa, bloques libres, mayor hueco y uso del disco después de cada evento. -Mapa del disco (solo si tiene 256 bloques o menos): un carácter por bloque, "." es libre y cada letra es un archivo. -Estadísticas finales al terminar.

Funciones principales: -disco_iniciar / disco_destruir: crean y liberan el disco dividido en bloques.

-disco_ocupar / disco_liberar: marcan un bloque como ocupado (con el id del archivo) o libre.

-disco_buscar_hueco: busca el primer hueco de n bloques seguidos (first-fit).

-disco_mayor_hueco / disco_fragmentacion: calculan el mayor hueco libre y la fragmentación externa.

-tabla_nuevo / tabla_activo_aleatorio: registran los archivos creados y eligen uno activo al azar.

-asignar: calcula cuántos bloques de datos e índices necesita el archivo y los reserva según el mecanismo. Retorna ASIGNADO, SIN_ESPACIO o FRAGMENTADO.

-liberar_archivo: libera todos los bloques del archivo y lo marca como eliminado.

-localizar: encuentra el bloque que contiene una posición del archivo, y cuenta los accesos necesarios.

-entrada_leer: pide y valida los parámetros.

-simular: bucle principal. Lleva el reloj, crea archivos, y ejecuta la eliminación y el acceso periódicos.

-mostrar_estadisticas: imprime el resumen final.

Diseño: -Disco: un arreglo con un entero por bloque, que guarda el id del archivo que lo usa o -1 si está libre, más un contador de bloques libres. La cantidad de bloques es tamaño del disco / tamaño del bloque. Guardar el dueño de cada bloque permite saber siempre qué bloques tiene cada archivo y dónde están.

-Seguimiento de archivos: cada archivo guarda la lista de sus bloques de datos y de sus bloques índice, su tamaño y si sigue activo. Los archivos eliminados quedan en la tabla marcados como inactivos, para poder contar cuántos se crearon y cuántos se eliminaron.

-Contigua: se busca el primer hueco con suficientes bloques seguidos (first-fit). Si no hay bloques libres suficientes, se termina por falta de espacio. Si hay libres pero no seguidos, se termina por fragmentación externa. Para encontrar un bloque se calcula directo (inicio + bloque lógico), por lo que siempre cuesta 1 acceso.

-Enlazada: cada bloque guarda un puntero de 4 bytes al siguiente, así que de cada bloque solo se usan (tamaño del bloque - 4) bytes para datos. Los bloques pueden estar sueltos por el disco, por lo que la fragmentación externa no impide crear archivos. Para llegar al bloque n hay que recorrer la cadena desde el principio, así que cuesta n + 1 accesos.

-Indexada: los bloques índice ocupan espacio real en el disco. Cada bloque índice guarda (punteros por bloque - 1) punteros a datos y el último apunta al siguiente bloque índice, de modo que un archivo grande usa varios índices encadenados. El costo de acceso es la cantidad de índices que se recorren más el bloque de datos (2 accesos si está en el primer índice, 3 si está en el segundo, y así).

-Eventos periódicos: el reloj de la simulación avanza de a un segundo. Cada 2 segundos se crea un archivo. Pasados los 30 segundos, cada 5 segundos se elimina un archivo activo al azar y después se accede a una posición al azar de otro archivo activo, por lo que el primer evento ocurre en el segundo 35.

-Fragmentación externa: se mide como el porcentaje de bloques libres que no están en el mayor hueco libre. Se registra en cada evento periódico. En enlazada e indexada se muestra igual, pero solo en contigua impide asignar archivos.

-Término: la simulación termina cuando un archivo nuevo no se puede asignar (sin espacio, o fragmentación externa en contigua), o con Ctrl+C. El manejador de Ctrl+C solo levanta una bandera, y el bucle se encarga de terminar y mostrar las estadísticas.

-Estadísticas finales: motivo del término, tiempo simulado, utilización del disco, espacio usado en punteros o bloques índice, archivos creados, eliminados y que quedan, fragmentación externa final, máxima y promedio, y promedio de accesos para localizar un bloque.

Pruebas: make pruebas Compila y corre las pruebas de los cuatro módulos (disco, entrada, asignación y simulador): bloques libres y ocupados, validación de parámetros, cantidad de bloques de cada mecanismo, costo de acceso, fragmentación, cuándo ocurren los eventos y cómo termina la simulación. Cada una termina con un mensaje de que todas las pruebas pasaron.