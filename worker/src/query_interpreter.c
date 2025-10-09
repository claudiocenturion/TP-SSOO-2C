#include "query_interpreter.h"
#include <stdio.h>
#include <stdlib.h>
#include <commons/collections/list.h>
#include <sys/file.h>
#include <string.h>

/*void leer_archivo_query(const char* path, int conexion_storage) {
    FILE* archivo = fopen(path, "r");
    
    if (archivo == NULL) {
        perror("No se pudo abrir el archivo de query");
        return;
    }

    char linea[256];
    //char *token;
    probando * token = malloc(sizeof(token)); 
    while (fgets(linea, sizeof(linea), archivo) != NULL) { //no se almacena todo el archivo de una, se almacena linea por linea
        printf("%s", linea);
        linea[strcspn(linea, "\n")] = '\0'; //CREATE MATERIAS:BASE TRUNCATE MATERIAS:BASE 1024 WRITE MATERIAS:BASE 0 SISTEMAS_OPERATIVOS FLUSH MATERIAS:BASE
        token->instruccion= strtok(linea, " ");
        printf("%s", token->instruccion);
        //strtok() recuerda internamente dónde se quedó la última vez que la llamaste. Por lo tanto, se llama a NULL en los siguientes llamados.
    }
    ejecutar_instrucciones(conexion_storage, archivo);
    fclose(archivo);
}

void ejecutar_instrucciones();*/
/*
mandar a ejecutar instrucciones 
*/

void leer_archivo_query(query *query_prueba) {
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
    }
    
    // en esta parte hacer el query_finish xq salio del while -> quiere decir que ejecuto todas las instrucciones

    fclose(archivo);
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