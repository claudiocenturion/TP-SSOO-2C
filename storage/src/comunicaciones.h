#ifndef _COMUNICACIONES_
#define _COMUNICACIONES_
#include "estructuras_modulos.h"
#include <utils/cliente.h>
#include <utils/servidor.h>

typedef struct {
    int cliente_fd;
    t_log* unLogger;
} argumentos_hilo;


typedef enum{
    CREATE=7,
    TRUNCATE=8,
    WRITE=9,
    READ=10,
    TAG=11,
    COMMIT=12,
    FLUSH=13,
    DELETE=14,
    END=15,
    PAGE_FAULT=16,
    ESCRIBIR_BLOQUE=17,
} Instrucciones;

void registrar_modulo(int cliente_fd, int handshake, t_log* logger);
void* atender_cliente(void* args_ptr);
int esperar_cliente(int socket_servidor, t_log* logger);
int hacer_handshake(int socket_cliente, t_log* logger);
void inicializar_listas(void);
void desconectar_modulo(int handshake, int cliente_fd, t_log* logger);


#endif