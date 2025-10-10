#include <utils/servidor.h>
#include <utils/cliente.h>
#include "query_interpreter.h"
#include "enviar_worker.h"

uint8_t PC = 0;// PENSAR COMO HACER PARA RESETEAR ESTE PC CADA VEZ QUE SE DESALOJE Y TERMINA UNA QUERY

/*void ciclo_worker(int conexion_master, t_log* logger) {
    while (1) {
        int size;
        query * query_prueba = malloc(sizeof(query));
        query_prueba->path_query = recibir_buffer(&size, conexion_master); // Espera path del master
        if (query_prueba->path_query == NULL) {
            log_error(logger, "Error al recibir path o conexión cerrada.");
            break;
        }
        log_info(logger, "Path recibido de QUERY: %s", query_prueba->path_query);

        
        if (recv(conexion_master, &(query_prueba->id_query), sizeof(uint8_t), MSG_WAITALL) <= 0) {
            log_error(logger, "Error al recibir id_query o conexión cerrada.");
            free(query_prueba->path_query);
            break;
        }
        log_info(logger, "El id de QUERY es: %d", query_prueba->id_query);

        // Simular ejecución de la query
        leer_archivo_query(query_prueba); // O tu función real de ejecución
        usleep(7000000); // Simula ejecución (7 segundos)

        // Avisar al master que terminó
        uint32_t query_finish = 8; // Usá el mismo valor que espera el master
        send(conexion_master, &query_finish, sizeof(uint32_t), 0);
        
        free(query_prueba);
    }
}*/
bool detener_ejecucion = false;
pthread_mutex_t mutex_control = PTHREAD_MUTEX_INITIALIZER;
int conexion_master_global = -1;

// ---------------- Función: hilo escucha master ---------------- //
void* hilo_escucha_master(void* arg, t_log* logger) {
    int conexion_master = *(int*)arg;

    while (1) {
        uint32_t codigo;
        if (recv(conexion_master, &codigo, sizeof(uint32_t), MSG_WAITALL) <= 0) {
            printf("Desconectado del master o error en recv\n");
            break;
        }

        switch (codigo) {
            case DESALOJO:
                printf("Recibí señal de DESALOJO del master\n");
                pthread_mutex_lock(&mutex_control);
                detener_ejecucion = true;
                pthread_mutex_unlock(&mutex_control);
                printf("Desalojo recibido del master\n");
                break;

                case QUERY:  // Nueva query (después del desalojo)
                // Aquí sí recibir path e id_query
                int size;
                char* path = recibir_buffer(&size, conexion_master);
                log_info(logger, "Path NUEVO recibido de QUERY: %s", path);
                uint8_t id_query;
                if (recv(conexion_master, &id_query, sizeof(uint8_t), MSG_WAITALL) <= 0) {
                    log_error(logger, "Error al recibir id_query.");
                    free(path);
                    
                }
                log_info(logger, "Id de QUERY NUEVO recibido de QUERY: %d", id_query);
                // ... resto del código
                break;

            default:
                printf("Código desconocido: %d\n", codigo);
                break;
        }
    }

    return NULL;
}

void ciclo_worker(int conexion_master, t_log* logger) {
    conexion_master_global = conexion_master;

    // Crear hilo para escuchar mensajes del master
    pthread_t hilo_escucha;
    pthread_create(&hilo_escucha, NULL, hilo_escucha_master, &conexion_master);
    pthread_detach(hilo_escucha);

    // Hilo principal: espera paths de querys
    while (1) {
        uint32_t codigo;
        if (recv(conexion_master, &codigo, sizeof(uint32_t), MSG_WAITALL) <= 0) {
            log_error(logger, "Error o desconexión con master.");
            break;
        }

        switch (codigo) {
            case QUERY_PATH2: {
                int size;
                char* path = recibir_buffer(&size, conexion_master);
                if (!path) {
                    log_error(logger, "Error al recibir path.");
                    break;
                }

                uint8_t id_query;
                if (recv(conexion_master, &id_query, sizeof(uint8_t), MSG_WAITALL) <= 0) {
                    log_error(logger, "Error al recibir id_query.");
                    free(path);
                    break;
                }

                pthread_mutex_lock(&mutex_control);
                detener_ejecucion = false; // reset antes de ejecutar
                pthread_mutex_unlock(&mutex_control);

                log_info(logger, "Ejecutando QUERY %d: %s", id_query, path);
                leer_archivo_query(path, logger, conexion_master, id_query);
                free(path);
                break;
            }

            default:
                log_warning(logger, "Opcode desconocido: %d", codigo);
                break;
        }
    }
}

void leer_archivo_query(const char* path, t_log* logger, int conexion_master, uint8_t id_query) {
    FILE* archivo = fopen(path, "r");
    if (!archivo) {
        perror("No se pudo abrir el archivo de query");
        return;
    }

    char linea[256];

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        // Chequeamos si el master pidió desalojo
        pthread_mutex_lock(&mutex_control);
        bool stop = detener_ejecucion;
        pthread_mutex_unlock(&mutex_control);

        if (stop) {
            log_warning(logger, "Desalojo detectado, deteniendo query %d", id_query);
            uint32_t op = QUERY_DESALOJADA;
            send(conexion_master, &op, sizeof(uint32_t), 0);

            fclose(archivo);
            return;
        }

        linea[strcspn(linea, "\r\n")] = '\0';
        log_info(logger, "Ejecutando instrucción: %s", linea);

        // Simular trabajo
        usleep(1000000); // 1 segundo por instrucción
    }

    fclose(archivo);

    // Si terminó sin desalojo
    uint32_t op = QUERY_DESALOJADA;
    send(conexion_master, &op, sizeof(uint32_t), 0);
    log_info(logger, "Query %d finalizada correctamente", id_query);
}
int main(int argc, char* argv[]) {
    t_config* config;
    char* PUERTO_MASTER;
    char* IP_MASTER;
    char * LOG_LEVEL;
    char* PUERTO_STORAGE;
    char* IP_STORAGE;
    int TAM_MEMORIA;
    int RETARDO_MEMORIA;
    char* ALGORITMO_REEMPLAZO;
    char* PATH_SCRIPTS;


    int *conexion_master = malloc(sizeof(int));
    int *conexion_storage = malloc(sizeof(int));


    char* archivo_config = argv[1];
    uint16_t id_worker = atoi(argv[2]);

    config = iniciar_config(archivo_config);

    IP_MASTER = config_get_string_value(config, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(config, "PUERTO_MASTER");
    LOG_LEVEL = config_get_string_value(config, "LOG_LEVEL");
    IP_STORAGE = config_get_string_value(config, "IP_STORAGE");
    PUERTO_STORAGE = config_get_string_value(config, "PUERTO_STORAGE");

    int levelWorker = level_del_log(LOG_LEVEL);

    t_log* logger =  iniciar_logger("worker.log","WORKER_LOGGER", levelWorker);
	log_info(logger, "Hola! Soy un log");

    *conexion_master = crear_conexion(IP_MASTER, PUERTO_MASTER);

    *conexion_storage = crear_conexion(IP_STORAGE, PUERTO_STORAGE);
    
    int32_t handshake = WORKER;


    send(*conexion_master, &handshake, sizeof(int32_t), 0);
    
    int32_t result;
    recv(*conexion_master, &result, sizeof(int32_t), MSG_WAITALL);

     if (result == 0) {
        log_info(logger, "Handshake OK");
    } else {
        log_error(logger, "Handshake ERROR");
    }
    enviar_identificador(*conexion_master, id_worker);
    //HANDSHAKE PARA STORAGE
    send(*conexion_storage, &handshake, sizeof(int32_t), 0);
    recv(*conexion_storage, &result, sizeof(int32_t), MSG_WAITALL);
    

    if (result == 0) {
        log_info(logger, "Handshake OK");
    } else {
        log_error(logger, "Handshake ERROR");
    }
    uint32_t block_size = recibir_tamanio_bloque(*conexion_storage);
    log_info(logger, "Tamaño de bloque recibido de STORAGE: %d", block_size);
    enviar_identificador(*conexion_storage, id_worker);
    
    paquete(*conexion_master);
    paquete(*conexion_storage);

    //int size;
    //char* path = recibir_buffer(&size, *conexion_master);//RECIBIR PATH

    //log_info(logger, "Path recibido de QUERY: %s", path);
    //uint8_t id_query;
    //recv(*conexion_master, &id_query, sizeof(uint8_t), MSG_WAITALL);//RECIBIR ID_QUERY
    //log_info(logger, "El id de QUERY es: %d", id_query);

    //query* query = malloc(sizeof(query));
    //query->id_query=id_query;
    //query->path_query= path;

    //leer_archivo_query(query->path_query);
    //uint32_t query_finish=8;
    

    ciclo_worker(*conexion_master, logger);

    t_list* lista_conexiones = list_create();

    list_add(lista_conexiones, conexion_master);
    list_add(lista_conexiones, conexion_storage);


    terminar_programa(lista_conexiones, logger, config);
    //terminar_programa(*conexion_storage, logger, config);


    return 0;
}
