/*1️⃣ Idea general

Tenés dos hilos en el worker:

Hilo de ejecución:

Ejecuta instrucciones una por una.

Antes de ejecutar cada instrucción, revisa si debe desalojar (flag compartido).

Si debe desalojar: guarda estado (ProgramCounter, registros, etc.) y termina el hilo.

Hilo de escucha:

Escucha mensajes del módulo Master (por socket).

Cuando recibe señal de desalojo, pone un flag compartido que el hilo de ejecución revisa.
✅ En este ejemplo:

desalojar es un flag volatile para que los cambios sean visibles entre hilos.

Hilo de ejecución revisa el flag antes de cada instrucción.

Hilo de escucha puede modificar el flag en cualquier momento.

3️⃣ Cosas a tener en cuenta

Sincronización:

Si guardás estructuras más complejas que un simple bool (ej: ProgramCounter, registros), usá un mutex para proteger la escritura/lectura.

No bloquear el hilo de ejecución:

Nunca pongas al hilo de ejecución a esperar el socket directamente; eso lo bloquearía.

Por eso es mejor un hilo separado para escuchar al master.

Preemption simulada:

Esto simula “preemption cooperativa”: el hilo de ejecución coopera revisando el flag antes de cada instrucción.

No es preemption real, pero para TP es suficiente.

Guardar estado seguro:

Cuando se desalojan, guardá todas las estructuras críticas (PC, registros, pila del proceso) dentro de un mutex para que el hilo de escucha no interfiera.

*/
/*
#include <pthread.h>
#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>

volatile bool desalojar = false; // flag compartido

// Función que simula la ejecución de instrucciones
void* ejecutar_instrucciones(void* arg) {
    int pc = 0;
    while (true) {
        if (desalojar) {
            printf("Desalojando en PC=%d\n", pc);
            break; // salimos y guardamos estado
        }

        printf("Ejecutando instrucción %d\n", pc);
        pc++; 
        sleep(1); // simulamos tiempo de ejecución
    }
    return NULL;
}

// Función que escucha al master
void* escuchar_master(void* arg) {
    // Simulación de mensaje de desalojo
    sleep(5); // master decide desalojar después de 5s
    desalojar = true;
    printf("Master pidió desalojo\n");
    return NULL;
}

int main() {
    pthread_t hilo_ejecucion, hilo_escucha;

    pthread_create(&hilo_ejecucion, NULL, ejecutar_instrucciones, NULL);
    pthread_create(&hilo_escucha, NULL, escuchar_master, NULL);

    pthread_join(hilo_ejecucion, NULL);
    pthread_join(hilo_escucha, NULL);

    printf("Worker finalizado\n");
    return 0;
}

*/

/*
+----------------------+
|    Hilo Ejecución    |
|----------------------|
| while (true):        |
|   check desalojar?   |<----+
|   ejecutar instrucción|     |
|   pc++               |     |
+----------------------+     |
                             |
                             | Flag desalojar
                             |
+----------------------+     |
|   Hilo Escucha Master|-----+
|----------------------|
| leer socket Master   |
| si desalojo:         |
|   desalojar = true   |
+----------------------+

Flujo paso a paso

Worker arranca → se crean dos hilos:

Hilo Ejecución: empieza a ejecutar instrucciones.

Hilo Escucha Master: se queda esperando mensajes del Master.

Hilo Ejecución:

Antes de cada instrucción revisa desalojar.

Si desalojar == true, guarda el estado del proceso (PC, registros, pila, etc.) y sale.

Hilo Escucha Master:

Lee del socket.

Cuando llega mensaje de desalojo, pone desalojar = true.

Esto despierta la acción de desalojo en el otro hilo.

Guardar estado seguro:

Usar mutex para proteger acceso a PC y registros compartidos.

Así no hay condiciones de carrera.

Finalización:

Hilo de ejecución termina.

Worker reporta a Master que fue desalojado.
*/
