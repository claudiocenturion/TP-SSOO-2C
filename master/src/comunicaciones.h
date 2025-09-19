#ifndef _COMUNICACIONES_
#define _COMUNICACIONES_

#include <utils/cliente.h>
#include <utils/servidor.h>

typedef struct {
    int cliente_fd;
    t_log* unLogger;
} argumentos_hilo;


void registrar_modulo(int cliente_fd, int handshake, t_log* logger);
void* atender_cliente(void* args_ptr);
int esperar_cliente(int socket_servidor, t_log* logger);

#endif