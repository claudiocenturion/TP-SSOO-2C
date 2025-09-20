#ifndef _PCB_
#define _PCB_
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

PCB* crear_pcb(int fd_query, char* path, uint8_t prioridad);

#endif