#ifndef _COMUNICACIONES_
#define _COMUNICACIONES_
#include "estructuras_modulos.h"
#include <utils/cliente.h>
#include <utils/servidor.h>

typedef struct {
    int cliente_fd;
    t_log* unLogger;
} argumentos_hilo;

typedef struct {
    int query_id;
    t_log* logger;
} argumentos_hilo_aging;

typedef enum{
    DESALOJAR =7,
    QUERY_FINISH =10,
    QUERY_DESALOJADA = 99,
    QUERY_READ = 100,
    WORKER_FS_ERROR = 150 
}op_code_query;

void registrar_modulo(int cliente_fd, int handshake, t_log* logger);
void* atender_cliente(void* args_ptr);
int esperar_cliente(int socket_servidor, t_log* logger);
int hacer_handshake(int socket_cliente, t_log* logger);
void inicializar_listas(void);
void desconectar_modulo(int handshake, int cliente_fd, t_log* logger);
void reenviar_path_query_id(int socker_worker, char* path, int id);


void replanificar(t_list* lista_workers, t_log* logger);//funcion para replanificar la cola de ready



#endif