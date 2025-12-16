#ifndef _MODULOS_
#define _MODULOS_
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <string.h>
#include <semaphore.h>
#include <pthread.h>
typedef enum {
    READY,
    EXEC,
    EXIT
} estados;

typedef struct {
    int fd_query;
    char *path_query;
    uint32_t path_length;
    estados estado;
    int tiempo_esperando;
    uint8_t id;
    int prioridad;
    uint16_t pc;
    //t_list* tabla_de_paginas;
    sem_t sem_aging_query;
    pthread_mutex_t mutex;
}PCB;

typedef struct{
    uint8_t query_id;
    uint16_t id;
    int cpu_fd;
    bool libre;
    uint8_t prioridad;
    uint8_t PC;// Cuando se desaloja tiene q guardar el PC para luego continuar donde staba
   // char * path_query_ejecucion;
    pthread_mutex_t mutex;
}worker;

PCB* crear_pcb(int fd_query, char* path, uint32_t path_length, uint8_t prioridad);
void destruir_pcb(PCB* pcb);
worker* crear_worker(uint16_t id, int cpu_fd);

#endif