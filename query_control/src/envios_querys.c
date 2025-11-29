#include "envios_querys.h"
#include "utils/cliente.h"

//EL PROBLEMA ESTA EN QUE ESTA RECIBIENDO UN QUERY ADENTRO DEL SWITCH

void enviar_path_prioridad(int conexion, char* path, uint8_t prioridad, t_log* logger) {
    t_paquete* paquete = crear_paquete(QUERY);

    uint32_t path_len = strlen(path) + 1;
    agregar_a_paquete(paquete, &path_len, sizeof(uint32_t));
    agregar_a_paquete(paquete, path, path_len);
    agregar_a_paquete(paquete, &prioridad, sizeof(uint8_t));

    enviar_paquete(paquete, conexion);
    log_info(logger,"Solicitud de ejecución de Query: %s, prioridad: %d",path,prioridad);
    eliminar_paquete(paquete);
}

void recibir_lectura(int socket_cliente, t_log* logger) {
    uint32_t size;
    char* buffer = recibir_buffer(&size, socket_cliente);
    log_info(logger, "Lectura realizada: File <File:Tag>, contenido: %s", buffer);
    free(buffer);
}