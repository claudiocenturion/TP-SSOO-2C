#ifndef CLIENTE_H_
#define CLIENTE_H_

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
#include <readline/readline.h>


typedef struct {
    char* archivo_query;
    uint32_t prioridad;
} t_paquete_query;

typedef enum {
    MENSAJE,
    PAQUETE,
    QUERY,
    WORKER,
    STORAGE,
    MASTER,
    QUERY_PATH
} op_code;

typedef struct {
    int size;
    void* stream;
} t_buffer;

typedef struct {
    op_code codigo_operacion;
    t_buffer* buffer;
} t_paquete;

#include <stdint.h>

typedef enum {
    FS_RTA_OK      = 200,
    FS_RTA_ERROR   = 201,
    FS_RTA_READ_OK = 202
} op_code_fs_rta;

typedef enum {
    FS_ERR_NONE = 0,
    WORKER_DESCONECTADO = 35,
    FS_ERR_FILETAG_INEXISTENTE      = 36,
    FS_ERR_FILETAG_PREEXISTE        = 37,
    FS_ERR_ESPACIO_INSUFICIENTE     = 38,
    FS_ERR_ESCRITURA_NO_PERMITIDA   = 39,
    FS_ERR_FUERA_DE_LIMITE          = 40,
    FS_ERR_LECTURA_NO_PERMITIDA     = 41
} t_fs_error;

/*
 * Respuesta estándar Storage -> Worker
 * (para READ_OK se agrega un tercer campo: string data)
 */
typedef struct {
    uint32_t query_id;
    uint8_t  err;     // t_fs_error (0 si OK)
} t_fs_error_msg;

int crear_conexion(char* ip, char* puerto);
void enviar_mensaje(char* mensaje, int socket_cliente);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void liberar_conexion(int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
t_paquete* crear_paquete(op_code operacion);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
t_log* iniciar_logger(char* nombre_log, char * nombre_process, int level);
t_config* iniciar_config(char* config_file);
void terminar_programa(t_list *conexiones, t_log* logger, t_config* config);
int level_del_log(char * level);
void leer_consola(t_log* logger);
void paquete(int conexion);
void enviar_path(char* mensaje, int socket_cliente);
void enviar_mensaje_storage_instruccion(uint32_t op,char* mensaje, int socket_cliente);
void enviar_mensaje_read(char* mensaje, int socket_cliente);
#endif