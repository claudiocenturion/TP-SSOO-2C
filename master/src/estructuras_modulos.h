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

typedef enum {
    READY,
    EXEC,
    EXIT
} estados;

typedef struct {
    int fd_query;
    char *path_query;
    char *estado;
    int tiempo_esperando;
    int id;
    int prioridad;
}PCB;

typedef struct{
    int id;
    int cpu_fd;
    bool libre;
    uint8_t prioridad;
   // char * path_query_ejecucion;
}worker;

PCB* crear_pcb(int fd_query, char* path, uint8_t prioridad);

worker* crear_worker(uint16_t id, int cpu_fd);

#endif