#include "estructuras_modulos.h"

int ID_QUERY=1;
extern pthread_mutex_t mutex_query_id;

PCB* crear_pcb(int fd_query, char* path, uint32_t path_length, uint8_t prioridad){
    PCB * pcb_nuevo = malloc(sizeof(PCB));
    pcb_nuevo->fd_query = fd_query;
    pcb_nuevo->path_query = strdup(path);
    pcb_nuevo->path_length = path_length;
    pcb_nuevo->tiempo_esperando = 0;
    pcb_nuevo->prioridad = prioridad;
    pcb_nuevo->estado = READY;
    pcb_nuevo->pc = 0;
    pthread_mutex_init(&pcb_nuevo->mutex, NULL);//Inicializar el mutex INTERNO DEL PCB,ESTE ES PROPIO DE CADA QUERY
    pthread_mutex_lock(&mutex_query_id);
    pcb_nuevo->id= ID_QUERY++;
    pthread_mutex_unlock(&mutex_query_id);
    //pcb_nuevo->tabla_de_paginas = NULL;
    sem_init(&pcb_nuevo->sem_aging_query, 0, 0);
    return pcb_nuevo;
}

void destruir_pcb(PCB* pcb){
    free(pcb->path_query);
    sem_destroy(&pcb->sem_aging_query);
    free(pcb);
}


worker* crear_worker(uint16_t id, int cpu_fd) {
    worker* nuevo_worker = malloc(sizeof(worker));
    if (!nuevo_worker) return NULL;
    nuevo_worker->id = id;
    nuevo_worker->cpu_fd = cpu_fd;
    nuevo_worker->libre = true;
    nuevo_worker->PC = 0;
    nuevo_worker->prioridad = UINT8_MAX; //pone nro maximo de uint8_t;
    pthread_mutex_init(&nuevo_worker->mutex, NULL);//Inicializar el mutex INTERNO DEL WORKER,ESTE ES PROPIO DE CADA WORKER
    return nuevo_worker;
}