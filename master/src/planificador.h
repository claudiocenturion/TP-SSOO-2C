#ifndef _PLANIFICADOR_
#define _PLANIFICADOR_
#include "estructuras_modulos.h"
#include <commons/collections/queue.h>

worker * seleccionar_worker_libre(t_list* lista_workers);
void log_estado_workers(t_list* lista_workers, t_log* logger);
worker* seleccionar_worker(t_list* lista_workers, uint8_t prioridad_query, char* algoritmo_planificacion);
void interrumpir(worker* worker_prueba);
#endif