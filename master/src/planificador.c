#include "planificador.h"
#include "comunicaciones.h"
#include <stdbool.h>
#include <unistd.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include <semaphore.h>
#include <commons/log.h>
#include "pcb_io.h"

#define COLOR_RESET   "\033[0m"
#define COLOR_ROJO    "\033[1;31m"
#define COLOR_VERDE   "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN    "\033[1;36m"

extern char* TIEMPO_AGING;


extern sem_t sem_replanificar;
extern sem_t sem_aging;

extern t_list* cola_ready_aging;
extern pthread_mutex_t mutex_query;
extern pthread_mutex_t mutex_worker;
extern t_list* lista_workers;
extern char* ALGORITMO_PLANIFICACION;
extern t_list* lista_querys;
static bool estalibre(void* elem){
    worker* seleccionable = (worker*) elem;
    return seleccionable->libre;
}

static bool ordenar_queries_por_prioridad_descendente(void *query1, void* query2) {
    PCB* q1 = (PCB*) query1;
    PCB* q2 = (PCB*) query2;
    return q1->prioridad > q2->prioridad; 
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
    if(list_is_empty(lista_workers)){
        return NULL;
    }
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
    }else{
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

void interrumpir(worker* worker_prueba){
    uint32_t desalojo = 9;
    send(worker_prueba->cpu_fd,&(desalojo), sizeof(int32_t), 0);
}
void interrumpir_error(worker* worker_prueba){
    uint32_t desalojo_error = 11;
    send(worker_prueba->cpu_fd,&(desalojo_error), sizeof(int32_t), 0);
}

void* aplicar_aging(void* arg){
    PCB* query = (PCB*) arg;
    printf("CREANDO HILO AGING\n");
    while(1){
        usleep(atoi(TIEMPO_AGING)*1000);
        //sem_wait(&sem_aging);
        if(query->estado == READY && query->prioridad > 0){
            
            //query->tiempo_esperando++;
            query->prioridad--;
            //printf("Tiempo de espera: %d\n", query->tiempo_esperando);
            printf("Query %d: Aumentando prioridad: %d\n", query->id, query->prioridad);
            sem_post(&sem_replanificar);
        }
        else{
            //printf("No se puede aumentar la prioridad de la query %d y su prioridad es %d y su estado es %d\n", query->id, query->prioridad, query->estado);
            //break;
        }
        //else{break;}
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
    void* elemento = list_remove(pila, 0);
    return elemento;
}

PCB* buscar_query_por_query_id(uint8_t query_id){
    for (int i = 0; i < list_size(lista_querys); i++){
        PCB* query_aux = (PCB*)list_get(lista_querys, i);
        if (query_aux->id == query_id){
            return query_aux;
        }
    }
    return NULL;
}

// Función que corre en un hilo dedicado a replanificar queries desalojadas
void* hilo_replanificador(void* args_ptr) {
    t_log* logger = (t_log*) args_ptr;

    while (1) {
        sem_wait(&sem_replanificar);  // Espero que haya algo para replanificar
        pthread_mutex_lock(&mutex_query);
        list_sort(cola_ready_aging, ordenar_queries_por_prioridad_descendente);
        if (!list_is_empty(cola_ready_aging)) {
            PCB* query_a_replanificar = (PCB*)pop(cola_ready_aging); // saco la primera
            pthread_mutex_unlock(&mutex_query);
            log_info(logger, "Replanificando Query %d con prioridad %d", query_a_replanificar->id, query_a_replanificar->prioridad);

            // Buscar worker libre
            log_info(logger, "Lista de workers: %d", list_size(lista_workers));
            worker* w = seleccionar_worker(lista_workers, query_a_replanificar->prioridad, ALGORITMO_PLANIFICACION);
            printf("DEBUG 4\n");
            log_info(logger, "Worker seleccionado: %p", w);
            if(w == NULL && list_is_empty(lista_workers)){
                log_info(logger, "No hay workers libres");
                break;
            }
            log_info(logger, "Worker seleccionado: %p", w);
            if (w != NULL && w->libre) {
                pthread_mutex_lock(&mutex_query);
                query_a_replanificar->estado = EXEC;
                w->prioridad = query_a_replanificar->prioridad;
                w->libre = false;
                w->query_id = query_a_replanificar->id;
                pthread_mutex_unlock(&mutex_query);

                log_info(logger, "Se envía la Query <%d> (<%d>) al Worker <%d>", query_a_replanificar->id, query_a_replanificar->prioridad, w->id);
                enviar_pcb(w->cpu_fd, query_a_replanificar, 1);
            } else if (w != NULL && w->libre == false) {
                log_info(logger, COLOR_ROJO "Se desaloja la Query %d con prioridad %d del Worker %p" COLOR_RESET, query_a_replanificar->id, query_a_replanificar->prioridad, w);
                PCB* query_a_desalojar = buscar_query_por_query_id(w->query_id);
                interrumpir(w);
                log_info(logger, "Se desaloja la Query <%d> (<%d>) del Worker <%d> - Motivo: <PRIORIDAD>", query_a_desalojar->id, query_a_desalojar->prioridad, w->id);
                pthread_mutex_lock(&mutex_query);
                //queue_pop(cola_ready);
                //pop(cola_ready_aging);
                pthread_mutex_unlock(&mutex_query);
                log_warning(logger,"SALE de la cola de READY");
        
                    w->libre = false;
                    w->prioridad = query_a_replanificar->prioridad;
                    w->query_id = query_a_replanificar->id;
                    query_a_replanificar->estado=EXEC;
                log_info(logger,"El Worker seleccionado es el WORKER :%d con fd:%d",w->id,w->cpu_fd);
                
                uint32_t cancelar_query = 1;
                enviar_pcb(w->cpu_fd, query_a_replanificar, cancelar_query);
                log_warning(logger,"Se envio el ID de la QUERY al worker");
                printf("EL PATH SE MANDO\n");
                log_info(logger, "Se envía la Query <%d> al Worker <%d>", query_a_replanificar->id, w->id);
            }
            else if (w == NULL) {
                // Si no hay worker libre, vuelve a la cola de desalojadas
                pthread_mutex_lock(&mutex_query);
                list_add_in_index(cola_ready_aging, 0, query_a_replanificar);
                pthread_mutex_unlock(&mutex_query);
            }
            
        }
        pthread_mutex_unlock(&mutex_query);
       //sem_post(&sem_aging); 
    }
    return NULL;
}
