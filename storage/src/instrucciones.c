#include "instrucciones.h"

#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>

extern t_log* logger;
extern char* PUNTO_MONTAJE;

// Crear un nuevo File:Tag
void crear_file_tag(char* file, char* tag) {
    char path_file[256];
    char path_tag[512];
    char path_metadata[512];
    char path_logical[512];

    
    chdir(PUNTO_MONTAJE); //estamos parados aca: /home/utnso/storage
    chdir("files");// ahora aca /home/utnso/storage/files

    
    sprintf(path_file, "%s", file); //armamos la cadena con el archivo que nos llega
    mkdir(path_file, 0777); //creamos la carpeta

    // 3️ Crear carpeta del tag
    sprintf(path_tag, "%s/%s", path_file, tag);
    mkdir(path_tag, 0777);//creamos el tag dentro de la carpeta

    // 4️ Crear metadata.config
    sprintf(path_metadata, "%s/metadata.config", path_tag);
    FILE* metadata = fopen(path_metadata, "w");
    if (!metadata) {
        log_error(logger, "Error al crear metadata de %s:%s", file, tag);
        return;
    }

    fprintf(metadata,"TAMANIO=0\n""BLOCKS=[]\n""ESTADO=WORK_IN_PROGRESS\n");
    fclose(metadata);

    // 5️ Crear carpeta logical_blocks/
    sprintf(path_logical, "%s/logical_blocks", path_tag);
    mkdir(path_logical, 0777);

    log_info(logger, "CREATE -> File: %s | Tag: %s creado correctamente", file, tag);
}

void escribir_instruccion(char* file, char* tag, char* contenido, char* direccion){

}

void modificar_tamanio(char* file, char* tag, uint32_t tamanio){
    char path[512];
    char linea[512];
    char linea2[512];
    char nuevo_contenido[4096] = ""; // buffer para reescribir el archivo

    chdir("/MATERIAS/BASE");

    sprintf(path, "%s/%s/metadata.config", file, tag);
    FILE *archivo = fopen(path, "r");
    if (!archivo) {
        perror("Error al abrir metadata.config");
        return;
    }

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        if (strncmp(linea, "BLOCKS=", 7) == 0) {
            sprintf(linea, "BLOCKS=[%d]\n", tamanio);
        }
        strcat(nuevo_contenido, linea);
    }

    fclose(archivo);

    archivo = fopen(path, "w");
    if (!archivo) {
        perror("Error al reabrir metadata.config");
        return;
    }

    fputs(nuevo_contenido, archivo);
    fclose(archivo);

    archivo = fopen(path, "r");
    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        printf("%s", linea);
    }

    printf("Archivo actualizado correctamente.\n");
}