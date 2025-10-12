#ifndef _QUERY_INTERPETER_
#define _QUERY_INTERPRETER_
#include <stdint.h>
#include <commons/log.h>
#include "pcb.h"

typedef enum{
    CREATE,
    TRUNCATE,
    WRITE,
    READ,
    TAG,
    COMMIT,
    FLUSH,
    DELETE,
    END,
} Instrucciones;

typedef enum{
    QUERY_INFO,//Recibir QUERY_ID Y PATH
    QUERY_PATH2,
    QUERY_TERMINADA,// Mensaje al master para q libere el worker
    DESALOJO=9
} master_cod_op;

typedef struct {
    uint8_t id_query;
    char* path_query;
    uint8_t pc;
}query;

typedef struct {
    char* path;
    uint8_t id_query;
    uint8_t pc;
} query_pendiente;

typedef struct{
    char* instruccion; //dsp cambiar por Instrucciones instruccion;
    char* file_tag;
    char* file;
    char* tag;   
    char* direccion;
    char* contenido;
}probando;

//void leer_archivo_query(PCB *query);// funcion para SIMULAR que "ejecuta"
void leer_archivo_query(PCB* query_ejecutar, t_log* logger, int conexion_master);
void ejecutar_instrucciones(void);

typedef struct {
    int conexion_master;
    t_log* logger;
} hilos_args;


#endif