#ifndef PCB_H
#define PCB_H

#include <stdint.h>
#include <commons/log.h>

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
    uint8_t pc;
}PCB;

#endif