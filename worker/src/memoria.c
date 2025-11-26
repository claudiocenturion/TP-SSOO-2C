#include "memoria.h"
#include <string.h>
extern int TAM_BLOCK;
extern t_memoria* memoria;
extern t_marco* tabla_de_marcos;
extern int CANT_MARCOS;
extern t_list* lista_de_tabla_de_paginas;
#define COLOR_RESET   "\033[0m"
#define COLOR_ROJO    "\033[1;31m"
#define COLOR_VERDE   "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN    "\033[1;36m"

int puntero_clock = 0;
void avanzar_puntero_clock(){
    puntero_clock= (puntero_clock + 1) % CANT_MARCOS;
}

/*int algoritmo_clock(t_log* logger){
    int vueltas = 0;
    while(true){//priemra vuelta checqueo q esten en u=0 y m=0, sino hay les bajo el bit de uso y hago la segunda vuelta
        int marco_libre = puntero_clock;
        if(tabla_de_marcos[puntero_clock].uso == false && tabla_de_marcos[puntero_clock].modificado == false){
            return marco_libre;
        }

        tabla_de_marcos[puntero_clock].uso = false;
        avanzar_puntero_clock();
        vueltas++;
        if(vueltas == CANT_MARCOS){
            break;
        }
    }
    
    vueltas = 0;
    while(true){//segunda vuelta chequeo u=0 y m=1
        int marco_libre = puntero_clock;
        if(tabla_de_marcos[puntero_clock].uso == false && tabla_de_marcos[puntero_clock].modificado == true){
            return marco_libre;
        }
        avanzar_puntero_clock();
        vueltas++;
        if(vueltas == CANT_MARCOS){
            break;
        }
    }
    return -1;
}*/

int algoritmo_clock(t_log* logger) {
    while (true) {
        int vueltas = 0;
        while (vueltas < CANT_MARCOS) {
            int marco = puntero_clock;
            if (!tabla_de_marcos[marco].uso && !tabla_de_marcos[marco].modificado) {
                return marco;
            }
            avanzar_puntero_clock();
            vueltas++;
        }

        vueltas = 0;
        while (vueltas < CANT_MARCOS) {
            int marco = puntero_clock;
            if (tabla_de_marcos[marco].uso) {
                tabla_de_marcos[marco].uso = false;
            } else if (!tabla_de_marcos[marco].uso && tabla_de_marcos[marco].modificado) {
                return marco;
            }
            avanzar_puntero_clock();
            vueltas++;
        }
    }

    return -1;
}


t_memoria* inicializar_memoria(uint32_t TAM_MEMORIA, uint32_t BLOCK_SIZE, t_log* logger) {
    //int CANT_MARCOS = TAM_MEMORIA / BLOCK_SIZE;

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
    for(int i = 0; i< CANT_MARCOS; i++){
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

t_tabla* buscar_tabla_de_paginas_por_file_tag(char* file, char* tag){
    for(int i = 0; i < list_size(lista_de_tabla_de_paginas); i++){
        t_tabla* tabla_de_paginas = list_get(lista_de_tabla_de_paginas, i);
        if(strcmp(tabla_de_paginas->file,file) == 0 && strcmp(tabla_de_paginas->tag,tag) == 0){
            return tabla_de_paginas;
        }
    }
    return NULL;
}


void enviar_pagina_al_storage(int conexion_storage, char* file, char* tag, int nro_pagina, void* contenido_pagina, uint32_t tam_bloque){
        uint16_t op_enviar_pagina = 17;   
        t_paquete* paquete = crear_paquete(op_enviar_pagina);

        int len_file = strlen(file) + 1;
        agregar_a_paquete(paquete, &len_file, sizeof(int));
        agregar_a_paquete(paquete, file, len_file);

        int len_tag = strlen(tag) + 1;
        agregar_a_paquete(paquete, &len_tag, sizeof(int));
        agregar_a_paquete(paquete, tag, len_tag);

        agregar_a_paquete(paquete, &nro_pagina, sizeof(int));

        agregar_a_paquete(paquete, &tam_bloque, sizeof(uint32_t));
        agregar_a_paquete(paquete, contenido_pagina, tam_bloque);

        enviar_paquete(paquete, conexion_storage);
        eliminar_paquete(paquete);
}

void enviar_pagina_desde_marco(int conexion_storage,char* file, char* tag, int nro_pagina, int nro_marco){
    //copia la pagina
    //copia una pagina entera de la memoria interna al storage
    char* pagina = malloc(TAM_BLOCK);
    memcpy(pagina, memoria->memoria_interna + (nro_marco * TAM_BLOCK), TAM_BLOCK);
    
    // Mostrar contenido que se está enviando
    printf(COLOR_CIAN "=== Enviando pagina %d (marco %d) de %s:%s ===\n" COLOR_RESET, nro_pagina, nro_marco, file, tag);
    printf("Contenido (%d bytes):\n", TAM_BLOCK);
    
    // Mostrar como string (hasta el primer \0)
    printf("Como string: \"%.*s\"\n", TAM_BLOCK, pagina);
    
    // Mostrar bytes en hexadecimal (primeros 64 bytes para no saturar)
    printf("Primeros bytes (hex): ");
    int bytes_a_mostrar = TAM_BLOCK < 64 ? TAM_BLOCK : 64;
    for(int i = 0; i < bytes_a_mostrar; i++) {
        printf("%02X ", (unsigned char)pagina[i]);
        if((i + 1) % 16 == 0) printf("\n");
    }
    printf("\n");
    
    // Mostrar caracteres imprimibles
    printf("Caracteres imprimibles: ");
    for(int i = 0; i < bytes_a_mostrar; i++) {
        if(pagina[i] >= 32 && pagina[i] < 127) {
            printf("%c", pagina[i]);
        } else {
            printf(".");
        }
    }
    printf("\n");
    
    enviar_pagina_al_storage(conexion_storage,file, tag, nro_pagina, pagina, TAM_BLOCK);
    free(pagina);
    //void* dir_marco = memoria->memoria_interna + (nro_marco * TAM_BLOCK);
    //enviar_pagina_al_storage(conexion_storage,file, tag, nro_pagina, dir_marco, TAM_BLOCK);
}


void pedir_pagina_al_storage(int conexion_storage, char* file, char* tag, int nro_pagina){
    uint16_t op_pedir_pagina = 16;
    t_paquete* paquete = crear_paquete(op_pedir_pagina);
    int len_file = strlen(file) + 1;
    int len_tag = strlen(tag) + 1;
    agregar_a_paquete(paquete, &len_file, sizeof(int));
    agregar_a_paquete(paquete, file, len_file);
    agregar_a_paquete(paquete, &len_tag, sizeof(int));
    agregar_a_paquete(paquete, tag, len_tag);
    agregar_a_paquete(paquete, &nro_pagina, sizeof(int));
    enviar_paquete(paquete, conexion_storage);
    eliminar_paquete(paquete);
}

void escribir_contenido_en_memoria(t_log* logger, int conexion_storage, t_list* tabla_de_paginas, uint32_t direccion_logica, char* contenido, char* file, char* tag) {
    int tamanio_contenido = strlen(contenido);
    int nro_pagina = obtener_nro_pagina(direccion_logica, TAM_BLOCK);
    int desplazamiento = obtener_desplazamiento(direccion_logica, TAM_BLOCK);
    int bytes_restantes = tamanio_contenido;

    char* ptr = contenido;

    while (bytes_restantes > 0) {
        int bytes_disponibles = TAM_BLOCK - desplazamiento;
        if (bytes_disponibles > bytes_restantes)
            bytes_disponibles = bytes_restantes;
        log_info(logger, COLOR_AMARILLO "DEBUG: Nro de pagina: %d" COLOR_RESET, nro_pagina);
        t_pagina* pagina = buscar_pagina(tabla_de_paginas, nro_pagina);
        if(pagina == NULL){
            log_info(logger, COLOR_AMARILLO "DEBUG: Pagina %d no encontrada" COLOR_RESET, nro_pagina);
        }
        log_info(logger, COLOR_AMARILLO "DEBUG: Pagina %d: %d" COLOR_RESET, nro_pagina, pagina->nro_marco);
        
        if (pagina == NULL || pagina->presencia == false) {
            log_info(logger,COLOR_ROJO "Page fault en pagina %d — solicitando bloque al Storage" COLOR_RESET, nro_pagina);

            //uint32_t op_page_fault = 9;
            //send(conexion_storage, &op_page_fault, sizeof(uint32_t), 0);
            //send(conexion_storage, &nro_pagina, sizeof(uint16_t), 0);
            pedir_pagina_al_storage(conexion_storage, file, tag, nro_pagina);
            log_info(logger, "Pagina %d solicitada al Storage", nro_pagina);
           
            char buffer_bloque[TAM_BLOCK];
            recv(conexion_storage, buffer_bloque, TAM_BLOCK, MSG_WAITALL);
            log_info(logger, "Pagina %d recibida del Storage", nro_pagina);
            int marco_libre = buscar_marco_libre(memoria->bitarray_memoria, logger);
            log_info(logger, "Marco libre: %d", marco_libre);
            if(marco_libre == -1){
                marco_libre = algoritmo_clock(logger);
                t_marco* victima = &tabla_de_marcos[marco_libre];
                //limpiar el marco libre
                char* file_a_limpiar = victima->file;
                char* tag_a_limpiar = victima->tag;
                int nro_pagina_a_limpiar = victima->nro_pagina;
                log_info(logger, "La pagina a limpiar es: %d de file: %s y tag: %s", nro_pagina_a_limpiar, file_a_limpiar, tag_a_limpiar);
                t_tabla* tabla_a_limpiar = buscar_tabla_de_paginas_por_file_tag(file_a_limpiar, tag_a_limpiar);
                log_info(logger, "Tabla de paginas encontrada: %s %s", tabla_a_limpiar->file, tabla_a_limpiar->tag);
                t_pagina* pagina_a_limpiar = list_get(tabla_a_limpiar->tabla_de_paginas, nro_pagina_a_limpiar);
                pagina_a_limpiar->presencia = false;
                pagina_a_limpiar->nro_marco = -1;
                enviar_pagina_desde_marco(conexion_storage, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar, marco_libre);
                log_info(logger, "Pagina %d limpiada de la tabla de paginas", nro_pagina_a_limpiar);

                log_info(logger, "Limpiando marco %d: %s %s, Pagina %d", marco_libre, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar);
                free(victima->file);
                free(victima->tag);
                victima->file = NULL;
                victima->tag = NULL;
                victima->modificado = false;
                victima->uso = false;
                victima->nro_pagina = -1;
                log_info(logger, "El Marco %d limpiado quedo con file: %s y tag: %s", marco_libre, victima->file, victima->tag);

                //t_pagina* pagina_victima = buscar_pagina(lista_de_tabla_de_paginas, nro_pagina_a_limpiar);
                //pagina_victima->presencia = false;
                //pagina_victima->nro_marco = -1;

                bitarray_clean_bit(memoria->bitarray_memoria, marco_libre);
            }
           // tabla_de_marcos[marco_libre].file = file;
           // tabla_de_marcos[marco_libre].tag = tag;
           log_info(logger, COLOR_AMARILLO "DEBUG: Marco libre: %d" COLOR_RESET, marco_libre);
            tabla_de_marcos[marco_libre].nro_pagina = nro_pagina;
            log_info(logger, COLOR_AMARILLO "DEBUG 2 : Marco libre: %d" COLOR_RESET, marco_libre);
            memcpy(memoria->memoria_interna + marco_libre * TAM_BLOCK, buffer_bloque, TAM_BLOCK);
            bitarray_set_bit(memoria->bitarray_memoria, marco_libre);
            log_info(logger, COLOR_AMARILLO "DEBUG 3 : Marco libre: %d" COLOR_RESET, marco_libre);
            log_info(logger, COLOR_AMARILLO "LO QUE ROMPE ES ACA: %d" COLOR_RESET, pagina->nro_marco);
            pagina->nro_marco = marco_libre;
            log_info(logger, COLOR_AMARILLO "DEBUG 3.5 : Marco libre: %d" COLOR_RESET, marco_libre);
            pagina->presencia = true;
            log_info(logger, COLOR_AMARILLO "DEBUG 4 : Marco libre: %d" COLOR_RESET, marco_libre);
            tabla_de_marcos[marco_libre].file = malloc(strlen(file) + 1);
            strcpy(tabla_de_marcos[marco_libre].file, file);
            tabla_de_marcos[marco_libre].tag = malloc(strlen(tag) + 1);
            strcpy(tabla_de_marcos[marco_libre].tag, tag);
            tabla_de_marcos[marco_libre].modificado = true;
            tabla_de_marcos[marco_libre].uso = true;
            printf(COLOR_VERDE "Marco %d: %s %s, Pagina %d\n" COLOR_RESET, marco_libre, tabla_de_marcos[marco_libre].file, tabla_de_marcos[marco_libre].tag, nro_pagina);
        }
        log_info(logger, COLOR_VERDE "Escribiendo contenido en pagina %d" COLOR_RESET, nro_pagina);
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
    
    // Avisar al storage que no se solicitarán más páginas
    //uint16_t fin_solicitudes = 65535;
    //send(conexion_storage, &fin_solicitudes, sizeof(uint16_t), 0);
}


char* leer_de_memoria(
    t_log* logger,
    int conexion_storage,
    t_list* tabla_de_paginas,
    uint32_t direccion_logica,
    uint32_t cantidad,
    char* file,
    char* tag) {
    char* resultado = malloc(cantidad + 1);
    char* write_ptr = resultado;

    int bytes_restantes = cantidad;
    int nro_pagina = obtener_nro_pagina(direccion_logica, TAM_BLOCK);
    int desplazamiento = obtener_desplazamiento(direccion_logica, TAM_BLOCK);

    while (bytes_restantes > 0) {
        int bytes_disponibles = TAM_BLOCK - desplazamiento;
        if (bytes_disponibles > bytes_restantes)
            bytes_disponibles = bytes_restantes;

        log_info(logger, COLOR_AMARILLO "DEBUG READ: Nro de pagina: %d" COLOR_RESET, nro_pagina);
        t_pagina* pagina = buscar_pagina(tabla_de_paginas, nro_pagina);
        if(pagina == NULL){
            log_info(logger, COLOR_AMARILLO "DEBUG READ: Pagina %d no encontrada, creandola" COLOR_RESET, nro_pagina);
            pagina = malloc(sizeof(t_pagina));
            pagina->nro_pagina = nro_pagina;
            pagina->nro_marco = -1;
            pagina->presencia = false;
            pagina->modificado = false;
            pagina->uso = false;
            list_add(tabla_de_paginas, pagina);
        }

        if (pagina->presencia == false) {
            log_info(logger, COLOR_ROJO "Page fault en pagina %d — solicitando bloque al Storage (READ)" COLOR_RESET, nro_pagina);

            pedir_pagina_al_storage(conexion_storage, file, tag, nro_pagina);
            log_info(logger, "Pagina %d solicitada al Storage (READ)", nro_pagina);

            char buffer_bloque[TAM_BLOCK];
            recv(conexion_storage, buffer_bloque, TAM_BLOCK, MSG_WAITALL);
            log_info(logger, "Pagina %d recibida del Storage (READ)", nro_pagina);

            int marco_libre = buscar_marco_libre(memoria->bitarray_memoria, logger);
            log_info(logger, "Marco libre (READ): %d", marco_libre);
            if(marco_libre == -1){
                marco_libre = algoritmo_clock(logger);
                t_marco* victima = &tabla_de_marcos[marco_libre];
                // limpiar el marco libre
                char* file_a_limpiar = victima->file;
                char* tag_a_limpiar = victima->tag;
                int nro_pagina_a_limpiar = victima->nro_pagina;
                log_info(logger, "La pagina a limpiar (READ) es: %d de file: %s y tag: %s", nro_pagina_a_limpiar, file_a_limpiar, tag_a_limpiar);
                t_tabla* tabla_a_limpiar = buscar_tabla_de_paginas_por_file_tag(file_a_limpiar, tag_a_limpiar);
                log_info(logger, "Tabla de paginas encontrada (READ): %s %s", tabla_a_limpiar->file, tabla_a_limpiar->tag);
                t_pagina* pagina_a_limpiar = list_get(tabla_a_limpiar->tabla_de_paginas, nro_pagina_a_limpiar);
                pagina_a_limpiar->presencia = false;
                pagina_a_limpiar->nro_marco = -1;
                if(victima->modificado){
                    enviar_pagina_desde_marco(conexion_storage, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar, marco_libre);
                    log_info(logger, "Pagina %d limpiada de la tabla de paginas (READ)", nro_pagina_a_limpiar);
                }

                log_info(logger, "Limpiando marco (READ) %d: %s %s, Pagina %d", marco_libre, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar);
                free(victima->file);
                free(victima->tag);
                victima->file = NULL;
                victima->tag = NULL;
                victima->modificado = false;
                victima->uso = false;
                victima->nro_pagina = -1;
                log_info(logger, "El Marco %d limpiado (READ) quedo con file: %s y tag: %s", marco_libre, victima->file, victima->tag);

                bitarray_clean_bit(memoria->bitarray_memoria, marco_libre);
            }

            log_info(logger, COLOR_AMARILLO "DEBUG READ: Marco libre: %d" COLOR_RESET, marco_libre);
            tabla_de_marcos[marco_libre].nro_pagina = nro_pagina;
            memcpy(memoria->memoria_interna + marco_libre * TAM_BLOCK, buffer_bloque, TAM_BLOCK);
            bitarray_set_bit(memoria->bitarray_memoria, marco_libre);

            pagina->nro_marco = marco_libre;
            pagina->presencia = true;

            tabla_de_marcos[marco_libre].file = malloc(strlen(file) + 1);
            strcpy(tabla_de_marcos[marco_libre].file, file);
            tabla_de_marcos[marco_libre].tag = malloc(strlen(tag) + 1);
            strcpy(tabla_de_marcos[marco_libre].tag, tag);
            tabla_de_marcos[marco_libre].modificado = false; // lectura, no modificamos
            tabla_de_marcos[marco_libre].uso = true;
            printf(COLOR_VERDE "Marco %d (READ): %s %s, Pagina %d\n" COLOR_RESET, marco_libre, tabla_de_marcos[marco_libre].file, tabla_de_marcos[marco_libre].tag, nro_pagina);
        }

        // Leer contenido desde memoria
        void* origen = memoria->memoria_interna + pagina->nro_marco * TAM_BLOCK + desplazamiento;
        memcpy(write_ptr, origen, bytes_disponibles);

        pagina->uso = true;

        bytes_restantes -= bytes_disponibles;
        write_ptr += bytes_disponibles;
        nro_pagina++;
        desplazamiento = 0;
    }

    resultado[cantidad] = '\0';
    return resultado;
}

t_tabla* duplicar_tabla_de_paginas(t_tabla* tabla_origen){
    t_tabla* tabla_destino = malloc(sizeof(t_tabla));
    tabla_destino->file = strdup(tabla_origen->file);
    tabla_destino->tag = strdup(tabla_origen->tag);
    tabla_destino->query_id = tabla_origen->query_id;
    tabla_destino->tabla_de_paginas = list_create();
    list_add(lista_de_tabla_de_paginas, tabla_destino);
    for(int i = 0; i < list_size(tabla_origen->tabla_de_paginas); i++){
        t_pagina* pagina = list_get(tabla_origen->tabla_de_paginas, i);
        t_pagina* pagina_destino = malloc(sizeof(t_pagina));
        pagina_destino->nro_pagina = pagina->nro_pagina;
        pagina_destino->nro_marco = pagina->nro_marco;
        pagina_destino->presencia = pagina->presencia;
        pagina_destino->modificado = pagina->modificado;
        pagina_destino->uso = pagina->uso;
        list_add(tabla_destino->tabla_de_paginas, pagina_destino);
    }
    return tabla_destino;
}