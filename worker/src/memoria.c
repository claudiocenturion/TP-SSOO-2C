#include "memoria.h"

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
    return direccion_logica / BLOCK_SIZE;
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
    log_error(logger, "Pagina %d no encontrada", nro_pagina);
    return -1;
}


t_list* llenar_tabla_de_paginas(t_list* tabla_de_paginas, uint16_t cantidad_paginas){
    
    if (list_size(tabla_de_paginas) < cantidad_paginas){
     for(int i = list_size(tabla_de_paginas); i < cantidad_paginas; i++){
        t_pagina* pagina = malloc(sizeof(t_pagina));
        pagina->nro_pagina = i;
        pagina->nro_marco = 0;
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