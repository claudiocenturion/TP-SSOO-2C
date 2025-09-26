#ifndef _PLANIFICADOR_
#define _PLANIFICADOR_
#include "estructuras_modulos.h"
#include <commons/collections/queue.h>

worker * seleccionar_worker_libre(t_list* lista_workers);

worker* seleccionar_worker(t_list* lista_workers, uint8_t prioridad_query);

#endif