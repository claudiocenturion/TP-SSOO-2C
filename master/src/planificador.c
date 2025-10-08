#include "planificador.h"
#include <stdbool.h>
static bool estalibre(void* elem){
    worker* seleccionable = (worker*) elem;
    return seleccionable->libre;
}

static bool ordenado_por_prioridad_descentente(void *worker1, void* worker2) {
    worker* actual = (worker*) worker1;
    worker* sgte = (worker*) worker2;
    return actual->prioridad > sgte->prioridad;
}


worker * seleccionar_worker_libre(t_list* lista_workers){
    worker* seleccionado = list_find(lista_workers, estalibre);
    return seleccionado;
}

static worker* worker_con_menor_prioridad(t_list* lista_workers, uint8_t prioridad_query){
    t_list * lista_aux = list_duplicate(lista_workers);
    list_sort(lista_aux,ordenado_por_prioridad_descentente);
    worker* resultado = NULL;
    for(int i = 0; i < list_size(lista_aux); i++){
        worker * worker_aux = (worker*)list_get(lista_aux, i);
        if (worker_aux->prioridad < prioridad_query){
        resultado = worker_aux;
        break;
        }
    }
    list_destroy(lista_aux);
    return resultado;
}

worker* seleccionar_worker(t_list* lista_workers, uint8_t prioridad_query){
    worker* libre = seleccionar_worker_libre(lista_workers);
    if(libre != NULL){return libre;}
       

    return worker_con_menor_prioridad(lista_workers, prioridad_query);
    
}
