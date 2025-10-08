#include "query_handler.h"
#include <utils/cliente.h>
#include <utils/servidor.h>
#include <commons/collections/list.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
// RECIBIR QUERY DESDE QUERYCONTROL
t_query_info recibir_query_desde_querycontrol(t_buffer* buffer) {
    t_query_info query_info;
    
    // Deserializar siguiendo el protocolo: [path_len][path][prioridad]
    int desplazamiento = 0;
    
    // Deserializar path_len
    memcpy(&query_info.path_len, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    
    // Deserializar path
    query_info.path = malloc(query_info.path_len);
    memcpy(query_info.path, buffer->stream + desplazamiento, query_info.path_len);
    desplazamiento += query_info.path_len;
    
    // Deserializar prioridad
    memcpy(&query_info.prioridad, buffer->stream + desplazamiento, sizeof(uint8_t));
    
    return query_info;
}


// SERIALIZAR QUERY PARA ENVÍO
t_buffer* crear_buffer_query(uint32_t path_len, const char* path, uint8_t query_id) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    
    // Calcular tamaño total: path_len + path + query_id
    buffer->size = sizeof(uint32_t) + path_len + sizeof(uint8_t);
    buffer->stream = malloc(buffer->size);
    
    int desplazamiento = 0;
    
    // Serializar path_len
    memcpy(buffer->stream + desplazamiento, &path_len, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    
    // Serializar path
    memcpy(buffer->stream + desplazamiento, path, path_len);
    desplazamiento += path_len;
    
    // Serializar query_id
    memcpy(buffer->stream + desplazamiento, &query_id, sizeof(uint8_t));
    
    return buffer;
}

// DESERIALIZAR QUERY RECIBIDA
void deserializar_query_buffer(t_buffer* buffer, uint32_t* path_len, char* path, uint8_t* query_id) {
    int desplazamiento = 0;
    
    // Deserializar path_len
    memcpy(path_len, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    
    // Deserializar path (asumiendo que path ya tiene memoria asignada)
    memcpy(path, buffer->stream + desplazamiento, *path_len);
    desplazamiento += *path_len;
    
    // Deserializar query_id
    memcpy(query_id, buffer->stream + desplazamiento, sizeof(uint8_t));
}

// CREAR PAQUETE PARA ENVÍO
t_paquete* crear_paquete_query(uint32_t path_len, const char* path, uint8_t query_id) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = QUERY;
    paquete->buffer = crear_buffer_query(path_len, path, query_id);
    return paquete;
}

// REENVIAR QUERY AL WORKER
void reenviar_query_al_worker(int fd_worker, uint32_t path_len, const char* path, uint8_t query_id) {
    // Crear paquete siguiendo el protocolo de la guía
    t_paquete* paquete = crear_paquete_query(path_len, path, query_id);
    
    // Enviar paquete al worker
    enviar_paquete(paquete, fd_worker);
    
    // Liberar memoria
    eliminar_paquete(paquete);
}
