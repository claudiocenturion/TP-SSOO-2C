#include "enviar_worker.h"
#include "utils/cliente.h"
#include "utils/servidor.h"

void enviar_identificador(int conexion, uint16_t prioridad){
    t_paquete* paquete = crear_paquete(WORKER);

    agregar_a_paquete(paquete, &prioridad, sizeof(uint16_t));

    enviar_paquete(paquete, conexion);
    eliminar_paquete(paquete);
}

void deserializar_tamanio_bloque_buffer(t_buffer* buffer, uint32_t* block_size) {
    memcpy(block_size, buffer->stream, sizeof(uint32_t));
}

uint32_t recibir_tamanio_bloque(int conexion) {
    // Leer código de operación y buffer usando utils
    int cod_op = recibir_operacion(conexion);
    if (cod_op == -1) return 0; // Error de conexión
    
    int size;
    void* payload = recibir_buffer(&size, conexion);
    if (payload == NULL) return 0;
    
    t_buffer buffer = { .size = size, .stream = payload };
    uint32_t block_size;
    deserializar_tamanio_bloque_buffer(&buffer, &block_size);
    
    free(payload);
    return block_size;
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

