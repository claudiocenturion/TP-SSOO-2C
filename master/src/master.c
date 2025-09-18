#include <utils/servidor.h>
#include <utils/cliente.h>



t_list * lista_workers;
t_list * lista_querys;

int id=0;

typedef struct {
    char *path_query;
    char *estado;
    int tiempo_esperando;
    int id;
    int prioridad;
}PCB;



int main(int argc, char* argv[]) {
    char* TIEMPO_AGING;
	char* ALGORITMO_PLANIFICACION;
	int PUERTO_ESCUCHA;
	char* LOG_LEVEL;

    t_config* config;
    config = iniciar_config("master.config");

    TIEMPO_AGING = config_get_string_value (config, "TIEMPO_AGING");
    ALGORITMO_PLANIFICACION = config_get_string_value (config, "ALGORITMO_PLANIFICACION");
    PUERTO_ESCUCHA= config_get_int_value (config, "PUERTO_ESCUCHA");
    LOG_LEVEL = config_get_string_value (config, "LOG_LEVEL");

    int log_level_master = level_del_log(LOG_LEVEL);

    t_log* logger =  iniciar_logger("master.log","MASTER_LOGGER", log_level_master);
	log_info(logger, "Hola! Soy un log");

    int server_fd = iniciar_servidor(PUERTO_ESCUCHA, logger);
    log_info(logger, "Servidor listo para recibir al cliente");

    // IMPORTANTE: esperar_cliente() maneja múltiples clientes y procesa paquetes
    // La versión anterior solo aceptaba una conexión pero no procesaba datos
    esperar_cliente(server_fd, logger);

    return 0;
}
