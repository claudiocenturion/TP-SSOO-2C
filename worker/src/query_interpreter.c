#include "query_interpreter.h"
#include <stdio.h>
#include <stdlib.h>
#include <commons/collections/list.h>
#include <sys/file.h>
#include <string.h>
#include <unistd.h>
#include <commons/log.h>
#include <pthread.h>
#include <stdbool.h>
#include <semaphore.h>
#include <utils/cliente.h>

#define MAX_LINE 256
extern bool detener_ejecucion;
extern pthread_mutex_t mutex_control;

void leer_archivo_query(PCB* query_ejecutar, t_log* logger, int conexion_master) {
    FILE* archivo = fopen(query_ejecutar->path_query, "r");
    if (!archivo) {
        log_error(logger, "No se pudo abrir el archivo %s", query_ejecutar->path_query);
        return;
    }

    char linea[256];
    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        pthread_mutex_lock(&mutex_control);
        bool stop = detener_ejecucion;
        pthread_mutex_unlock(&mutex_control);

        if (stop) {
            log_warning(logger, "Desalojo detectado durante la ejecución de %d", query_ejecutar->id);
            uint32_t op = 10;
            printf("SE ESTA DESALOJANDOOOOOOOOO");
            send(conexion_master, &op, sizeof(uint32_t), 0);
            printf("SE ENVIO EL DESALOJO AL MASTER");
            //guardar_pcb(query_ejecutar->id_query,query_ejecutar->path, query_ejecutar->pc);
            //enviar pcb al master
            fclose(archivo);
            return;
        }

        linea[strcspn(linea, "\r\n")] = '\0';
        log_info(logger, "Ejecutando instrucción: %s", linea);
        query_ejecutar->pc = query_ejecutar->pc + 1;
        usleep(1000000);
    }

    fclose(archivo);
    uint32_t op = 10;
    send(conexion_master, &op, sizeof(uint32_t), 0);
    log_info(logger, "Query %d finalizada correctamente", query_ejecutar->id);
}

void ejecutar_instrucciones();

/*void leer_archivo_query(const char* path) {
    FILE* archivo = fopen(path, "r");
    if (archivo == NULL) {
        perror("No se pudo abrir el archivo de query");
        return;
    }

    char linea[256];
    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        printf("%s", linea);
    }

    fclose(archivo);
}

void ejecutar_instrucciones();*/