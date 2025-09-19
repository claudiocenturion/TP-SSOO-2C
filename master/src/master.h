#ifndef _MASTER_
#define _MASTER_

typedef enum {
    READY,
    EXEC,
    EXIT
} estados;

typedef struct {
    char *path_query;
    char *estado;
    int tiempo_esperando;
    int id;
    int prioridad;
}PCB;

typedef struct{
    int id;
    bool libre;
}Worker;


#endif