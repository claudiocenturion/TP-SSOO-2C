#include "estructuras_modulos.h"

int ID_QUERY=1;

PCB* crear_pcb(int fd_query, char* path, uint32_t path_length, uint8_t prioridad){
    PCB * pcb_nuevo = malloc(sizeof(PCB));
    pcb_nuevo->fd_query = fd_query;
    pcb_nuevo->path_query = strdup(path);
    pcb_nuevo->path_length = path_length;
    pcb_nuevo->tiempo_esperando = 0;
    pcb_nuevo->prioridad = prioridad;
    pcb_nuevo->estado = READY;
    //poner mutex_lock
    //ZONA CRITICA
    pcb_nuevo->id= ID_QUERY++;
    //ZONA CRITICA
    //poner mutex_unlock
    return pcb_nuevo;
    // DESPUES HAY Q LIBERAR TODO ESTO!!!!!
}

worker* crear_worker(uint16_t id, int cpu_fd) {
    worker* nuevo_worker = malloc(sizeof(worker));
    if (!nuevo_worker) return NULL;
    nuevo_worker->id = id;
    nuevo_worker->cpu_fd = cpu_fd;
    nuevo_worker->libre = true;
    nuevo_worker->PC = 0;
    // nuevo_worker->prioridad = prioridad; // Si usás prioridad
    return nuevo_worker;
}