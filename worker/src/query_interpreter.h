#ifndef _QUERY_INTERPETER_
#define _QUERY_INTERPRETER_
#include <stdint.h>
#include <commons/log.h>
#include <utils/cliente.h>
#include <utils/servidor.h>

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
    uint32_t tamanio;
    char* file_tag_destino;
}probando;

void ejecutar_create(probando* token, int conexion_storage);
void ejecutar_truncate(probando* token, int conexion_storage);
void ejecutar_write(probando* token, int conexion_storage);
void ejecutar_read(probando* token, int conexion_storage);
void ejecutar_tag(probando* token, int conexion_storage);
void ejecutar_commit(probando* token, int conexion_storage);
void ejecutar_flush(probando* token, int conexion_storage);
void ejecutar_delete(probando* token, int conexion_storage);

void ejecutar_instrucciones(probando* token, int conexion_storage);

t_buffer* crear_buffer_instruccion(const probando* inst);
t_paquete* crear_paquete_instruccion(const probando* inst, op_code codigo);
void enviar_instruccion(int fd_destino, const probando* inst, op_code codigo);


#endif