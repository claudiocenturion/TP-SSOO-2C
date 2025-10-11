#ifndef SERVIDOR_H_
#define SERVIDOR_H_

#include <utils/cliente.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <string.h>
#include <pthread.h>

int iniciar_servidor(int puerto, t_log* logger);
int esperar_cliente(int socket_servidor, t_log* logger);
t_list* recibir_paquete(int socket_cliente);
void recibir_mensaje(int socket_cliente, t_log* logger);
char* recibir_mensaje_con_respuesta(int socket_cliente, t_log* logger);
int recibir_operacion(int socket_cliente);
//void* recibir_buffer(int* size, int socket_cliente);
void* recibir_buffer(uint32_t* size, int socket_cliente);
void iterator(char* value);
void iterator_int(int value);
void recibir_mensaje_worker(int socket_cliente, t_log* logger);

#endif