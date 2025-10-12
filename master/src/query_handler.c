#include "query_handler.h"
#include "estructuras_modulos.h"
#include <utils/cliente.h>
#include <utils/servidor.h>
#include <commons/collections/list.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>


void enviar_query_al_worker(int worker_fd, PCB* query) {
    int32_t codigo = QUERY;
    send(worker_fd, &codigo, sizeof(int32_t), 0);
    enviar_pcb(worker_fd, query, QUERY);
}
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



t_query_info recibir_datos_query(int fd_origen) {
    t_query_info query_info = {0};

    
    t_list* lista = recibir_paquete(fd_origen);
    
    uint32_t path_len = *(uint32_t*) list_get(lista, 0);
    char* path_original = list_get(lista, 1);
    uint8_t prioridad = *(uint8_t*) list_get(lista, 2);

    query_info.path_len = path_len;
    query_info.path = strdup(path_original);
    query_info.prioridad = prioridad;

    list_destroy_and_destroy_elements(lista, free);

    return query_info;
}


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


t_buffer* crear_buffer_pcb(const PCB* pcb) {
    // Calcular tamaño del payload
    uint32_t path_length = pcb->path_length;
    int payload_size = sizeof(int32_t)               // fd_query
                     + sizeof(uint32_t)              // path_length
                     + path_length                   // path_query (incluye \0)
                     + sizeof(uint8_t)               // estado
                     + sizeof(int32_t)               // tiempo_esperando
                     + sizeof(uint8_t)               // id
                     + sizeof(int32_t)               // prioridad
                     + sizeof(uint8_t);              // pc

    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = payload_size;
    buffer->stream = malloc(buffer->size);

    int desplazamiento = 0;
    memcpy(buffer->stream + desplazamiento, &pcb->fd_query, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(buffer->stream + desplazamiento, &path_length, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(buffer->stream + desplazamiento, pcb->path_query, path_length);
    desplazamiento += path_length;

    uint8_t estado_u8 = (uint8_t) pcb->estado;
    memcpy(buffer->stream + desplazamiento, &estado_u8, sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);

    memcpy(buffer->stream + desplazamiento, &pcb->tiempo_esperando, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(buffer->stream + desplazamiento, &pcb->id, sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);

    memcpy(buffer->stream + desplazamiento, &pcb->prioridad, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(buffer->stream + desplazamiento, &pcb->pc, sizeof(uint8_t));

    return buffer;
}

PCB* deserializar_pcb_de_buffer(t_buffer* buffer) {
    PCB* pcb = malloc(sizeof(PCB));
    int desplazamiento = 0;
    uint32_t path_length = 0;

    memcpy(&pcb->fd_query, buffer->stream + desplazamiento, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(&path_length, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    pcb->path_length = path_length;

    pcb->path_query = malloc(path_length);
    memcpy(pcb->path_query, buffer->stream + desplazamiento, path_length);
    desplazamiento += path_length;

    uint8_t estado_u8;
    memcpy(&estado_u8, buffer->stream + desplazamiento, sizeof(uint8_t));
    pcb->estado = (estados) estado_u8;
    desplazamiento += sizeof(uint8_t);

    memcpy(&pcb->tiempo_esperando, buffer->stream + desplazamiento, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(&pcb->id, buffer->stream + desplazamiento, sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);

    memcpy(&pcb->prioridad, buffer->stream + desplazamiento, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(&pcb->pc, buffer->stream + desplazamiento, sizeof(uint8_t));

    return pcb;
}

t_paquete* crear_paquete_pcb(const PCB* pcb, op_code codigo) {
    t_paquete* paquete = crear_paquete(codigo);
    if (paquete->buffer) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
    }
    paquete->buffer = crear_buffer_pcb(pcb);
    return paquete;
}

void enviar_pcb(int fd_destino, const PCB* pcb, op_code codigo) {
    t_paquete* paquete = crear_paquete_pcb(pcb, codigo);
    enviar_paquete(paquete, fd_destino);
    eliminar_paquete(paquete);
}

PCB* recibir_pcb(int fd_origen, int* out_op_code) {
    // Leer código de operación y buffer usando utils
    int cod_op = recibir_operacion(fd_origen);
    if (out_op_code) *out_op_code = cod_op;
    if (cod_op == -1) return NULL;

    int size;
    void* payload = recibir_buffer(&size, fd_origen);
    if (payload == NULL) return NULL;

    t_buffer buffer = { .size = size, .stream = payload };
    PCB* pcb = deserializar_pcb_de_buffer(&buffer);
    free(payload);
    return pcb;
}
