#ifndef _ENVIOS_WORKERS_
#define _ENVIOS_WORKERS_
#include <stdint.h>
#include <utils/cliente.h>
void enviar_identificador(int conexion, uint16_t prioridad);
uint32_t recibir_tamanio_bloque(int conexion);
void deserializar_tamanio_bloque_buffer(t_buffer* buffer, uint32_t* block_size);


typedef enum {
    READY,
    EXEC,
    EXIT
} estados;

typedef struct {
    int fd_query;
    char *path_query;
    uint32_t path_length;
    estados estado;
    int tiempo_esperando;
    uint8_t id;
    int prioridad;
    uint8_t pc;
}PCB;

t_buffer* crear_buffer_pcb(const PCB* pcb);
PCB* deserializar_pcb_de_buffer(t_buffer* buffer);
t_paquete* crear_paquete_pcb(const PCB* pcb, op_code codigo);

// Envío/Recepción de PCB por socket (usa utils: recibir_operacion/recibir_buffer)
void enviar_pcb(int fd_destino, const PCB* pcb, op_code codigo);
PCB* recibir_pcb(int fd_origen, int* out_op_code);

#endif