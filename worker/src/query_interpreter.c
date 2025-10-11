#include "query_interpreter.h"
#include "enviar_worker.h"
#include <stdio.h>
#include <stdlib.h>
#include <commons/collections/list.h>
#include <sys/file.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>
/*void leer_archivo_query(query *query_prueba) {
    FILE* archivo = fopen(query_prueba->path_query, "r");
    if (archivo == NULL) {
        perror("No se pudo abrir el archivo de query");
        return;
    }

    char linea[256];
    
    while (fgets(linea, sizeof(linea), archivo) != NULL) { //no se almacena todo el archivo de una, se almacena linea por linea
        //chequeo de desalojo
        probando * token = malloc(sizeof(probando));
        linea[strcspn(linea, "\r\n")] = '\0'; //\0CREATE MATERIAS:BASE\0
        if (!token) return;
        token->instruccion = strtok(linea, " ");
        token->file_tag = strtok(NULL, " "); //strtok() recuerda internamente dónde se quedó la última vez que lo llamamos. Por lo tanto, se llama a NULL en los siguientes llamados. (si pusieramos strtok(linea, " ") vuelve a comenzar por el comienzo de la linea)     
        token->direccion= strtok(NULL, " ");     
        token->contenido= strtok(NULL, " ");      
        
        token->file = strtok(token->file_tag, ":");
        token->tag = strtok(NULL, ":");

        printf("Instrucción: %s\n", token->instruccion);
        printf("File: %s\n", token->file);
        printf("Tag: %s\n", token->tag);
        printf("Dirección: %s\n",token->direccion);
        printf("Contenido: %s\n\n",token->contenido);

        // ejecutar_instrucciones(conexion_storage, archivo);
        query_prueba->pc = query_prueba->pc + 1;
        free(token);


        /*Falta poder sacar todo del while(ahora solo lee e imprime por pantalla, se pisan los datos cada iteracion). Deberiamos poder guardar en memoria 
        para luego utilizarlo. Quizas al final del while poner un list_add para agrefar la estructura a una lista(?*/
    /*}
    
    // en esta parte hacer el query_finish xq salio del while -> quiere decir que ejecuto todas las instrucciones

    fclose(archivo);
}
*/
/*
mandar a ejecutar instrucciones 
void ejecutar_instrucciones();
*/

/*void leer_archivo_query(const char* path, t_log* logger, int conexion_master, uint8_t id_query) {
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
            log_warning(logger, "⚠️ Desalojo detectado, deteniendo query %d", id_query);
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
    uint32_t op = QUERY_FINISH;
    send(conexion_master, &op, sizeof(uint32_t), 0);
    log_info(logger, "✅ Query %d finalizada correctamente", id_query);
}*/