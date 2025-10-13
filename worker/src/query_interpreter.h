#ifndef _QUERY_INTERPETER_
#define _QUERY_INTERPRETER_
#include <stdint.h>
#include <commons/log.h>

typedef struct {
    char* path;
    uint8_t pc;
    uint8_t id_query;
} query_pendiente;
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
    QUERY_TERMINADA=8,// Mensaje al master para q libere el worker
    DESALOJO,
    QUERY_DESALOJADA 
} master_cod_op;

typedef struct {
    uint8_t id_query;
    char* path_query;
    uint8_t pc;
}query;

typedef struct{
    char* instruccion; //dsp cambiar por Instrucciones instruccion;
    char* file_tag;
    char* file;
    char* tag;   
    char* direccion;
    char* contenido;
}probando;


//void leer_archivo_queryleer_archivo_query(char* path,t_log* logger, int conexion_master, int id_query);
void leer_archivo_queryleer_archivo_query(query_pendiente* query,t_log* logger, int conexion_master);
void ejecutar_instrucciones(probando* token, int conexion_storage);

#endif