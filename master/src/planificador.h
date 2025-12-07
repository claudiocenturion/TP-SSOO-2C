#ifndef _PLANIFICADOR_
#define _PLANIFICADOR_
#include "estructuras_modulos.h"
#include <commons/collections/queue.h>

worker * seleccionar_worker_libre(t_list* lista_workers);
void log_estado_workers(t_list* lista_workers, t_log* logger);
worker* seleccionar_worker(t_list* lista_workers, uint8_t prioridad_query, char* algoritmo_planificacion);
void interrumpir(worker* worker_prueba);
void interrumpir_error(worker* worker_prueba);
void query_aging(int query_id, t_log* logger);
void* aplicar_aging(void* arg);
void replanificar(t_list* lista_workers, t_log* logger);
void push(t_list* pila, void* elemento);
void* pop(t_list* pila);
void* hilo_replanificador(void* args_ptr);
#endif