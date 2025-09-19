#include "envios_querys.h"
#include "utils/cliente.h"

void enviar_path_prioridad(int conexion, char* path, uint8_t prioridad) {
    t_paquete* paquete = crear_paquete(QUERY_PATH);

    uint32_t path_len = strlen(path) + 1;
    agregar_a_paquete(paquete, &path_len, sizeof(uint32_t));
    agregar_a_paquete(paquete, path, path_len);
    agregar_a_paquete(paquete, &prioridad, sizeof(uint8_t));

    enviar_paquete(paquete, conexion);
    eliminar_paquete(paquete);
}

