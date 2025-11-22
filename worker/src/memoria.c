#include "memoria.h"
#include <string.h>
extern int TAM_BLOCK;
extern t_memoria* memoria;

t_memoria* inicializar_memoria(uint32_t TAM_MEMORIA, uint32_t BLOCK_SIZE, t_log* logger) {
    int CANT_MARCOS = TAM_MEMORIA / BLOCK_SIZE;

    int bytes_necesarios = ceil((double)CANT_MARCOS / 8.0);

    t_memoria* memoria = malloc(sizeof(t_memoria));
    memoria->memoria_interna = malloc(TAM_MEMORIA);

    char* bitarray_buffer = calloc(bytes_necesarios, sizeof(char));

    memoria->bitarray_memoria = bitarray_create_with_mode(bitarray_buffer, bytes_necesarios, LSB_FIRST);

    log_info(logger, "Memoria inicializada con %d marcos (%d bytes de bitmap)", CANT_MARCOS, bytes_necesarios);

    for (int i = 0; i < CANT_MARCOS; i++) {
        log_info(logger, "Marco %d: %d", i, bitarray_test_bit(memoria->bitarray_memoria, i));
    }

    return memoria;
}

int obtener_nro_pagina(uint16_t direccion_logica,uint32_t BLOCK_SIZE){
    int numero;
    numero = direccion_logica / BLOCK_SIZE;
    printf("Numero de pagina %d", numero);
    return numero;
}

int obtener_desplazamiento(uint16_t direccion_logica,uint32_t BLOCK_SIZE){
    return direccion_logica % BLOCK_SIZE;
}

int buscar_marco_libre(t_bitarray* bitarray_memoria, t_log* logger){
    for(int i = 0; i< bitarray_get_max_bit(bitarray_memoria); i++){
        if(bitarray_test_bit(bitarray_memoria, i) == 0){
            return i;
        }
    }
    log_error(logger, "No hay marcos libres");
    return -1;
}

t_pagina* buscar_pagina(t_list* tabla_de_paginas, uint16_t nro_pagina){
    
    for(int i = 0; i < list_size(tabla_de_paginas); i++){
        t_pagina* pagina = list_get(tabla_de_paginas, i);
        if(pagina->nro_pagina == nro_pagina){
            return pagina;
        }
    }
    return NULL;
}

t_list* llenar_tabla_de_paginas(t_list* tabla_de_paginas, uint16_t cantidad_paginas){
    
    if (list_size(tabla_de_paginas) < cantidad_paginas){
     for(int i = list_size(tabla_de_paginas); i < cantidad_paginas; i++){
        t_pagina* pagina = malloc(sizeof(t_pagina));
        pagina->nro_pagina = i;
        pagina->nro_marco = -1;
        pagina->presencia = false;
        pagina->modificado = false;
        pagina->uso = false;
        list_add(tabla_de_paginas, pagina);
        }      
    }else{
        // recorre la lista de atras para adelante y saca los elementos que sobran
        for(int i = list_size(tabla_de_paginas) - 1; i >= cantidad_paginas; i--){
            t_pagina* pagina = list_remove(tabla_de_paginas, i);
            free(pagina);
        }
        }
    
    return tabla_de_paginas;
}


void escribir_contenido_en_memoria(t_log* logger, int conexion_storage, t_list* tabla_de_paginas, uint32_t direccion_logica, char* contenido) {
    int tamanio_contenido = strlen(contenido);
    int nro_pagina = obtener_nro_pagina(direccion_logica, TAM_BLOCK);
    int desplazamiento = obtener_desplazamiento(direccion_logica, TAM_BLOCK);
    int bytes_restantes = tamanio_contenido;

    char* ptr = contenido;

    while (bytes_restantes > 0) {
        int bytes_disponibles = TAM_BLOCK - desplazamiento;
        if (bytes_disponibles > bytes_restantes)
            bytes_disponibles = bytes_restantes;

        t_pagina* pagina = buscar_pagina(tabla_de_paginas, nro_pagina);
        
        if (pagina == NULL || pagina->presencia == false) {
            printf("Page fault en pagina %d — solicitando bloque al Storage\n", nro_pagina);

            //uint32_t op_page_fault = 9;
            //send(conexion_storage, &op_page_fault, sizeof(uint32_t), 0);
            send(conexion_storage, &nro_pagina, sizeof(uint16_t), 0);

            
            char buffer_bloque[TAM_BLOCK];
            recv(conexion_storage, buffer_bloque, TAM_BLOCK, MSG_WAITALL);

            int marco_libre = buscar_marco_libre(memoria->bitarray_memoria, logger);
            
            memcpy(memoria->memoria_interna + marco_libre * TAM_BLOCK, buffer_bloque, TAM_BLOCK);
            bitarray_set_bit(memoria->bitarray_memoria, marco_libre);

            pagina->nro_marco = marco_libre;
            pagina->presencia = true;
        }

        // Escribir contenido
        void* destino = memoria->memoria_interna + pagina->nro_marco * TAM_BLOCK + desplazamiento;
        memcpy(destino, ptr, bytes_disponibles);

        pagina->modificado = true;
        pagina->uso = true;

        bytes_restantes -= bytes_disponibles;
        ptr += bytes_disponibles;
        nro_pagina++;
        desplazamiento = 0;
    }
}
/*
void escribir_contenido_en_memoria(t_log* logger, int conexion_storage, t_list* tabla_de_paginas, uint32_t direccion_logica, char* contenido)
{
    int tamanio_contenido = strlen(contenido);

    int nro_pagina = obtener_nro_pagina(direccion_logica, TAM_BLOCK);
    int desplazamiento = obtener_desplazamiento(direccion_logica, TAM_BLOCK);

    int bytes_restantes = tamanio_contenido;
    char* ptr = contenido;

    while (bytes_restantes > 0) {

        int bytes_disponibles = TAM_BLOCK - desplazamiento;
        if (bytes_disponibles > bytes_restantes)
            bytes_disponibles = bytes_restantes;

        t_pagina* pagina = buscar_pagina(tabla_de_paginas, nro_pagina);

        if (pagina == NULL || pagina->presencia == false) {
            printf("Page fault en pagina %d — solicitando bloque al Storage\n", nro_pagina);

            send(conexion_storage, &nro_pagina, sizeof(uint16_t), 0);

            char buffer_bloque[TAM_BLOCK];
            recv(conexion_storage, buffer_bloque, TAM_BLOCK, MSG_WAITALL);

            int marco_libre = buscar_marco_libre(memoria->bitarray_memoria, logger);

            memcpy(memoria->memoria_interna + marco_libre * TAM_BLOCK, buffer_bloque, TAM_BLOCK);

            bitarray_set_bit(memoria->bitarray_memoria, marco_libre);

            pagina->nro_marco = marco_libre;
            pagina->presencia = true;
        }

        void* destino = memoria->memoria_interna + pagina->nro_marco * TAM_BLOCK + desplazamiento;

        memcpy(destino, ptr, bytes_disponibles);

        pagina->modificado = true;
        pagina->uso = true;

        bytes_restantes -= bytes_disponibles;
        ptr += bytes_disponibles;

        if (desplazamiento + bytes_disponibles == TAM_BLOCK) {
            nro_pagina++;
            desplazamiento = 0;
        } else {
            desplazamiento += bytes_disponibles;
        }
    }
}*/