#include "estructuras_modulos.h"


worker* crear_worker(uint16_t id, int cpu_fd) {
    worker* nuevo_worker = malloc(sizeof(worker));
    if (!nuevo_worker) return NULL;
    nuevo_worker->id = id;
    nuevo_worker->cpu_fd = cpu_fd;
    nuevo_worker->libre = true;
    // nuevo_worker->prioridad = prioridad; // Si usás prioridad
    return nuevo_worker;
}