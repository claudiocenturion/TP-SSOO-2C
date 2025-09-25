#ifndef _COMUNICACIONES_
#define _COMUNICACIONES_
#include "pcb.h"
#include <utils/cliente.h>
#include <utils/servidor.h>

typedef struct {
    int cliente_fd;
    t_log* unLogger;
} argumentos_hilo;

typedef struct{
    int id;
    int cpu_fd;
    bool libre;
   // char * path_query_ejecucion;
}worker;


void registrar_modulo(int cliente_fd, int handshake, t_log* logger);
void* atender_cliente(void* args_ptr);
int esperar_cliente(int socket_servidor, t_log* logger);
int hacer_handshake(int socket_cliente, t_log* logger);
void inicializar_listas(void);
void desconectar_modulo(int handshake, int cliente_fd, t_log* logger);


#endif