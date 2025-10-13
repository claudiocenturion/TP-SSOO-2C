#include "planificador.h"
#include "comunicaciones.h"
#include <stdbool.h>
#include <unistd.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include <semaphore.h>
extern char* TIEMPO_AGING;

extern sem_t sem_replanificar;
extern sem_t sem_aging;
static bool estalibre(void* elem){
    worker* seleccionable = (worker*) elem;
    return seleccionable->libre;
}

static bool ordenado_por_prioridad_ascendente(void *worker1, void* worker2) {
    worker* w1 = (worker*) worker1;
    worker* w2 = (worker*) worker2;
    return w1->prioridad < w2->prioridad; // menor número = más prioridad
}

worker * seleccionar_worker_libre(t_list* lista_workers){
    worker* seleccionado = list_find(lista_workers, estalibre);
    return seleccionado;
}


static worker* worker_con_menor_prioridad(t_list* lista_workers, uint8_t prioridad_query){
    t_list * lista_aux = list_duplicate(lista_workers);
    list_sort(lista_aux, ordenado_por_prioridad_ascendente);

    worker* resultado = NULL;
    worker* menos_prioritario = list_get(lista_aux, list_size(lista_aux) - 1);

    // Si la query tiene mayor prioridad (número menor) que el menos prioritario, lo desaloja
    if (prioridad_query < menos_prioritario->prioridad) {
        resultado = menos_prioritario;
    }

    list_destroy(lista_aux);
    return resultado;
}

worker* seleccionar_worker(t_list* lista_workers, uint8_t prioridad_query, char* algoritmo_planificacion){
    if(strcmp(algoritmo_planificacion, "FIFO") == 0){//CASO FIFO ENTONCES SOLO AGARRA WORKERS LIBRES
        return seleccionar_worker_libre(lista_workers);
    }
    else if(strcmp(algoritmo_planificacion, "PRIORIDADES") == 0){// CASO PRIORIDADES ENTONCES AGARRA WORKERS LIBRES Y SI NO HAY DESALOJA AL DE MENOR PRIORIDAD
        worker* libre = seleccionar_worker_libre(lista_workers);
        if(libre != NULL) return libre;
        return worker_con_menor_prioridad(lista_workers, prioridad_query);
    }
    else{
        return NULL;
    }
}

void log_estado_workers(t_list* lista_workers, t_log* logger) {
    for (int i = 0; i < list_size(lista_workers); i++) {
        worker* w = list_get(lista_workers, i);
        log_info(logger, "Worker id=%d libre=%d prioridad=%u fd=%d",
                 w->id, w->libre ? 1 : 0, (unsigned)w->prioridad, w->cpu_fd);
    }
}
/*PCB* desalojar_worker(worker *worker_prueba){
    //interrumpir al worker_prueba
    //guardar el contexto de worker_prueba, es decir de la query que estaba ejecutando. Y actualizarlo en el master
    //
}*/
void interrumpir(worker* worker_prueba){
    uint32_t desalojo = 9;
    //uint32_t path_query = 1;
    printf("SE ESTA DESALOJANDOOOOOOOOO");
    send(worker_prueba->cpu_fd,&(desalojo), sizeof(int32_t), 0);
    //send(worker_prueba->cpu_fd,&(path_query),sizeof(int32_t),0);
}

void* aplicar_aging(void* arg){
    PCB* query = (PCB*) arg;
    while(1){
        sem_wait(&sem_aging);
        if(query->estado == READY){
            sleep(1);
            //query->tiempo_esperando++;
            query->prioridad--;
            //printf("Tiempo de espera: %d\n", query->tiempo_esperando);
            printf("Aumentando prioridad: %d\n", query->prioridad);
            sem_post(&sem_replanificar);
        }
        else{break;}
    }
    return NULL;
}

void query_aging(PCB* query){
    pthread_t hilo_aging;
    pthread_create(&hilo_aging, NULL, aplicar_aging, (void*) query);
    pthread_detach(hilo_aging);
}

void push(t_list* pila, void* elemento) {
    list_add(pila, elemento); 
}

void* pop(t_list* pila) {
    if (list_is_empty(pila)) {
        return NULL; 
    }
    void* elemento = list_remove(pila, list_size(pila)-1);
    return elemento;
}

void replanificar(t_list* lista_workers, t_log* logger){
    sem_wait(&sem_replanificar);
    list_sort(lista_workers, ordenado_por_prioridad_ascendente);
    printf("Replanificando\n");
    sem_post(&sem_aging);
}