#ifndef _PCB_
#define _PCB_
#include <stdint.h>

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

PCB* crear_pcb(int fd_query, char* path);

#endif