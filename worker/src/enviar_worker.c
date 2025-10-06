#include "enviar_worker.h"
#include "utils/cliente.h"


void enviar_identificador(int conexion, uint16_t prioridad){
    t_paquete* paquete = crear_paquete(WORKER);

    agregar_a_paquete(paquete, &prioridad, sizeof(uint16_t));

    enviar_paquete(paquete, conexion);
    eliminar_paquete(paquete);
}


