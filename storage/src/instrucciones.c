#include "instrucciones.h"
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <dirent.h>

extern t_log* logger;
extern char* PUNTO_MONTAJE;
#define BLOCK_SIZE 128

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
    char directorio[512];
    char nuevo_contenido[4096] = ""; // buffer para reescribir el archivo
    sprintf(directorio, "/%s/%s", file, tag);
    chdir(directorio);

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
        strcat(nuevo_contenido, linea); //se va concatenando cada linea del archivo en nuevo_contenido (en cada iteracion).
    }

    fclose(archivo);

    archivo = fopen(path, "w");
    if (!archivo) {
        perror("Error al reabrir metadata.config");
        return;
    }

    fputs(nuevo_contenido, archivo);
    fclose(archivo);

    //archivo = fopen(path, "r");
    //while (fgets(linea, sizeof(linea), archivo) != NULL) {
    //    printf("%s", linea);
    //}

    printf("Archivo actualizado correctamente.\n");
}
/*void modificar_tamanio(char* file, char* tag, uint32_t nuevo_tamanio) {
    char metadata_path[512];
    char bitmap [512] = "/home/utnso/storage/bitmap.bin";
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config", PUNTO_MONTAJE, file, tag);

    t_config* metadata = config_create(metadata_path);
    if (!metadata) {
        perror("No se pudo abrir metadata.config");
        return;
    }

    uint32_t tamanio_actual = config_get_int_value(metadata, "TAMAÑO");

    // Cargar bloques actuales
    char** bloques_actuales = config_get_array_value(metadata, "BLOCKS");
    int cantidad_actual = 0;
    for (int i = 0; bloques_actuales[i] != NULL; i++) cantidad_actual++;

    uint32_t cantidad_nueva = (nuevo_tamanio + BLOCK_SIZE - 1) / BLOCK_SIZE;

    printf("TRUNCATE: de %d bloques a %d bloques\n", cantidad_actual, cantidad_nueva);

    if (cantidad_nueva > cantidad_actual) {
        // Aumentar tamaño → agregar bloques
        int bloques_a_agregar = cantidad_nueva - cantidad_actual;

        // Abrir bitmap
        FILE* f_bitmap = fopen(bitmap, "r+");
        struct stat st;
        stat(bitmap, &st);
        char* data = malloc(st.st_size);
        fread(data, 1, st.st_size, f_bitmap);
        t_bitarray* bitmap = bitarray_create_with_mode(data, st.st_size, LSB_FIRST);

        // Buscar bloques libres
        for (int i = 0; i < bloques_a_agregar; i++) {
            int bloque_libre = -1;
            for (int j = 0; j < bitarray_get_max_bit(bitmap); j++) {
                if (!bitarray_test_bit(bitmap, j)) {
                    bloque_libre = j;
                    bitarray_set_bit(bitmap, j);
                    break;
                }
            }
            if (bloque_libre == -1) {
                printf("No hay bloques libres!\n");
                break;
            }

            // Crear hardlink
            char bloque_fisico[512];
            sprintf(bloque_fisico, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, bloque_libre);

            char bloque_logico[512];
            sprintf(bloque_logico, "%s/files/%s/%s/logical_blocks/%06d.dat",
                    PUNTO_MONTAJE, file, tag, cantidad_actual + i);

            link(bloque_fisico, bloque_logico);
            printf("Hardlink creado: %s -> %s\n", bloque_logico, bloque_fisico);
        }

        rewind(f_bitmap);
        fwrite(bitmap->bitarray, 1, st.st_size, f_bitmap);
        fclose(f_bitmap);
        bitarray_destroy(bitmap);
        free(data);
    }

    // Actualizar tamaño
    config_set_value(metadata, "TAMAÑO", string_itoa(nuevo_tamanio));
    config_save(metadata);
    config_destroy(metadata);

    printf("Metadata actualizada correctamente.\n");
}*/