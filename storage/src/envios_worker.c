#include "envios_worker.h"
#include "comunicaciones.h"
#include <utils/cliente.h>
#include <utils/servidor.h>
#include <stdlib.h>
#include <string.h>

// =========================
// HELPERS DE SERIALIZACIÓN
// =========================

// Crear buffer para tamaño de bloque
t_buffer* crear_buffer_tamanio_bloque(uint32_t block_size) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(uint32_t);
    buffer->stream = malloc(buffer->size);
    memcpy(buffer->stream, &block_size, sizeof(uint32_t));
    return buffer;
}

// Crear paquete para tamaño de bloque
t_paquete* crear_paquete_tamanio_bloque(uint32_t block_size) {
    t_paquete* paquete = crear_paquete(PAQUETE); // o un op_code específico si lo definen
    if (paquete->buffer) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
    }
    paquete->buffer = crear_buffer_tamanio_bloque(block_size);
    return paquete;
}

// =========================
// FUNCIÓN PRINCIPAL
// =========================

void enviar_tamanio_bloque(int conexion, uint32_t block_size) {
    // Crear paquete serializado
    t_paquete* paquete = crear_paquete_tamanio_bloque(block_size);
    
    // Enviar usando utils
    enviar_paquete(paquete, conexion);
    
    // Liberar memoria
    eliminar_paquete(paquete);
}

// =========================
// RECEPCIÓN Y DESERIALIZACIÓN
// =========================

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
