#include "file_system.h"

extern uint32_t FS_SIZE;
extern uint32_t BLOCK_SIZE;



void crear_filesystem(char* punto_montaje, t_log* logger){

    chdir(punto_montaje);
    mkdir("physical_blocks", 0777);
    mkdir("files", 0777);
    chdir("files");
    mkdir("initial_file", 0777);
    chdir("initial_file");
    mkdir("BASE", 0777);
    chdir("BASE");
    t_config* config;
    FILE* config_file = fopen("metadata.config", "w");
    
    fclose(config_file);
    config =config_create("metadata.config");
    mkdir("logical_blocks", 0777);
    chdir("logical_blocks");
    FILE* logical_blocks = fopen("0000.dat", "wb");
    
    fclose(logical_blocks);
    chdir("../../../../");
    chdir("physical_blocks");
    char nombre_archivo[50];
    for(int i = 0; i < FS_SIZE/BLOCK_SIZE; i++){
        
        sprintf(nombre_archivo, "block_%d.dat", i);
        FILE* blocks = fopen(nombre_archivo, "wb");
        if(!blocks){
            log_error(logger, "No se pudo crear el archivo %s", nombre_archivo);
            continue;
        }
        fclose(blocks);
    }
    chdir("..");

}

void cargar_filesystem_existente(char* punto_montaje, t_log* logger){
    //cargar el existente
}

void inicializar_file_system(char* punto_montaje, char* fresh_start, t_log* logger){

    if(strcmp(fresh_start, "TRUE") == 0){
        //crear filesystem nuevo
        crear_filesystem(punto_montaje, logger);
    }else{
        cargar_filesystem_existente(punto_montaje, logger);
    }
}