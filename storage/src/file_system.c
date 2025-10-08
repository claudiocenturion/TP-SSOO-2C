#include "file_system.h"


void crear_filesystem(char* punto_montaje, t_log* logger){

    chdir(punto_montaje);
    mkdir("physical_blocks", 0777);
    mkdir("files", 0777);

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