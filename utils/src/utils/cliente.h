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
void enviar_mensaje_write(char* mensaje, int socket_cliente);
#endif