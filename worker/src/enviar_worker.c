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

