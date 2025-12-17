#include "memoria.h"
#include <string.h>
#include "errores_storage.h"

extern int RETARDO_MEMORIA;
extern int TAM_BLOCK;
extern t_memoria* memoria;
extern t_marco* tabla_de_marcos;
extern int CANT_MARCOS;
extern t_list* lista_de_tabla_de_paginas;
extern char* ALGORITMO_REEMPLAZO;
#define COLOR_RESET   "\033[0m"
#define COLOR_ROJO    "\033[1;31m"
#define COLOR_VERDE   "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN    "\033[1;36m"


int puntero_clock = 0;

extern int fd_master;
extern int fd_storage;
//haceme una funcion que me devuelva la pagina de la tabla de paginas por el nro de pagina
t_pagina* buscar_pagina_por_nro_pagina(t_list* tabla_de_paginas, int nro_pagina){
    for(int i = 0; i < list_size(tabla_de_paginas); i++){
        t_pagina* pagina = list_get(tabla_de_paginas, i);
        if(pagina->nro_pagina == nro_pagina){
            return pagina;
        }
    }
    return NULL;
}

bool compare_paginas(void* a, void* b){ // tiene q ser un BOOL, para list_add_sorted
    return ((t_pagina*)a)->nro_pagina > ((t_pagina*)b)->nro_pagina;
}

void avanzar_puntero_clock(){
    puntero_clock= (puntero_clock + 1) % CANT_MARCOS;
}

t_list* lista_lru = NULL;

void inicializar_lru(void) {
    if (lista_lru) {
        list_destroy_and_destroy_elements(lista_lru, free);
    }
    lista_lru = list_create();
}


void actualizar_lru(int nro_marco, char* file, char* tag, int nro_pagina) {
    if (!lista_lru) inicializar_lru();

    // buscar si ya existe este marco
    for (int i = 0; i < list_size(lista_lru); i++) {
        t_entrada_lru* e = list_get(lista_lru, i);
        if (e->nro_marco == nro_marco) {
            // sacr
            t_entrada_lru* viejo = list_remove(lista_lru, i);
            free(viejo->file);
            free(viejo->tag);
            free(viejo);
            break;
        }
    }

    //agregar al princpio xq es el mas reciente
    t_entrada_lru* nueva = malloc(sizeof(t_entrada_lru));
    nueva->nro_marco = nro_marco;
    nueva->file = strdup(file);
    nueva->tag = strdup(tag);
    nueva->nro_pagina = nro_pagina;

    list_add_in_index(lista_lru, 0, nueva);
}


int algoritmo_lru(t_log* logger) {
    if (!lista_lru || list_is_empty(lista_lru)) {
        log_error(logger, "LRU: lista vacía al pedir víctima");
        return 0;
    }

    t_entrada_lru* victima = list_remove(lista_lru, list_size(lista_lru) - 1);

    log_info(logger, "REEMPLAZO DE PAGINA -> File: %s | Tag: %s | Página: %d | Marco: %d | Algoritmo: LRU",
             victima->file, victima->tag, victima->nro_pagina, victima->nro_marco);

    int marco = victima->nro_marco;

    free(victima->file);
    free(victima->tag);
    free(victima);

    return marco;
}

int algoritmo_clock(t_log* logger) {
    while (true) {
        int vueltas = 0;
        while (vueltas < CANT_MARCOS) {
            int marco = puntero_clock;
            if (!tabla_de_marcos[marco].uso && !tabla_de_marcos[marco].modificado) {
                avanzar_puntero_clock();
                return marco;
            }
            avanzar_puntero_clock();
            vueltas++;
        }
        vueltas = 0;
        while (vueltas < CANT_MARCOS) {
            int marco = puntero_clock;
            if (!tabla_de_marcos[marco].uso && tabla_de_marcos[marco].modificado) {
                avanzar_puntero_clock();
                return marco;
            }else{
                tabla_de_marcos[marco].uso = false;
            }
            avanzar_puntero_clock();
            vueltas++;
        }
    }

    return -1;
}

int reemplazo_clock(t_log* logger, int conexion_storage, uint16_t query_id, char* file, char* tag, int nro_pagina){
    int marco_libre = algoritmo_clock(logger);
    t_marco* victima = &tabla_de_marcos[marco_libre];

    // limpiar el marco libre
    char* file_a_limpiar = victima->file;
    char* tag_a_limpiar = victima->tag;
    int nro_pagina_a_limpiar = victima->nro_pagina;
    log_info(logger, "La pagina a limpiar es: %d de file: %s y tag: %s", nro_pagina_a_limpiar, file_a_limpiar, tag_a_limpiar);

    t_tabla* tabla_a_limpiar = buscar_tabla_de_paginas_por_file_tag(file_a_limpiar, tag_a_limpiar);
    log_info(logger, "Tabla de paginas encontrada: %s %s", tabla_a_limpiar->file, tabla_a_limpiar->tag);
    if(list_size(tabla_a_limpiar->tabla_de_paginas) == 0){
        log_error(logger, "ERROR: La tabla de páginas está vacía para file: %s, tag: %s", file_a_limpiar, tag_a_limpiar);
        return -1;
    }
    t_pagina* pagina_a_limpiar = buscar_pagina_por_nro_pagina(tabla_a_limpiar->tabla_de_paginas, nro_pagina_a_limpiar);
    //log_info(logger, "DEBUG LIST GET PAGINA A LIMPIAR: %d", pagina_a_limpiar->nro_pagina);
    if(pagina_a_limpiar == NULL){
        log_info(logger, COLOR_AMARILLO "DEBUG: Pagina %d no encontrada" COLOR_RESET, nro_pagina_a_limpiar);
        pagina_a_limpiar = malloc(sizeof(t_pagina));
        pagina_a_limpiar->nro_pagina = nro_pagina_a_limpiar;
        pagina_a_limpiar->nro_marco = -1;
        pagina_a_limpiar->presencia = false;
        pagina_a_limpiar->modificado = false;
        pagina_a_limpiar->uso = false;
        list_add_sorted(tabla_a_limpiar->tabla_de_paginas, pagina_a_limpiar, compare_paginas);
        printf(COLOR_VERDE "Pagina %d insertada en tabla de paginas" COLOR_RESET, nro_pagina_a_limpiar);
        //return NULL;
    }
    pagina_a_limpiar->presencia = false;
    pagina_a_limpiar->nro_marco = -1;
    pagina_a_limpiar->modificado = false;

    enviar_pagina_desde_marco(conexion_storage, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar, marco_libre, logger, query_id);
    log_info(logger,"“Query <%d>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>”", query_id, marco_libre, file_a_limpiar, tag_a_limpiar);
    log_info(logger, "Pagina %d limpiada de la tabla de paginas", nro_pagina_a_limpiar);

    log_info(logger, "Limpiando marco %d: %s %s, Pagina %d", marco_libre, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar);
    log_info(logger, "Query <%d>: Se reemplaza la página <%s:%s>/<%d> por la <%s:%s>/<%d>", query_id, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar, file, tag, nro_pagina);
    log_info(logger, "Query <%d>: Se asigna el Marco: <%d> a la Página: <%d> perteneciente al - File: <%s> - Tag: <%s>", query_id, marco_libre, nro_pagina, file, tag);
    free(victima->file);
    free(victima->tag);
    victima->file = NULL;
    victima->tag = NULL;
    victima->modificado = false;
    victima->uso = false;
    victima->nro_pagina = -1;
    log_info(logger, "El Marco %d limpiado quedo con file: %s y tag: %s", marco_libre, victima->file, victima->tag);

    bitarray_clean_bit(memoria->bitarray_memoria, marco_libre);
    
    return marco_libre;
}

int reemplazo_lru(int conexion_storage, t_log* logger, uint16_t query_id, char* file, char* tag, int nro_pagina) {
    int marco_libre = algoritmo_lru(logger);

    t_marco* victima = &tabla_de_marcos[marco_libre];

    char* file_a_limpiar = victima->file;
    char* tag_a_limpiar = victima->tag;
    int nro_pagina_a_limpiar = victima->nro_pagina;

    t_tabla* tabla = buscar_tabla_de_paginas_por_file_tag(file_a_limpiar, tag_a_limpiar);
    t_pagina* pag = buscar_pagina_por_nro_pagina(tabla->tabla_de_paginas, nro_pagina_a_limpiar);
    if(pag == NULL){
        log_info(logger, COLOR_AMARILLO "DEBUG: Pagina %d no encontrada" COLOR_RESET, nro_pagina_a_limpiar);
        pag = malloc(sizeof(t_pagina));
        pag->nro_pagina = nro_pagina_a_limpiar;
        pag->nro_marco = -1;
        pag->presencia = false;
        pag->modificado = false;
        pag->uso = false;
        list_add_sorted(tabla->tabla_de_paginas, pag, compare_paginas);
        printf(COLOR_VERDE "Pagina %d insertada en tabla de paginas" COLOR_RESET, nro_pagina_a_limpiar);
    }
    pag->presencia = false;
    pag->nro_marco = -1;
    pag->modificado = false;

    enviar_pagina_desde_marco(conexion_storage, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar, marco_libre, logger, query_id);
    log_info(logger,"“Query <%d>: Se libera el Marco: <%d> perteneciente al - File: <%s> - Tag: <%s>”", query_id, marco_libre, file_a_limpiar, tag_a_limpiar);
    log_info(logger, "Query <%d>: Se reemplaza la página <%s:%s>/<%d> por la <%s:%s>/<%d>", query_id, file_a_limpiar, tag_a_limpiar, nro_pagina_a_limpiar, file, tag, nro_pagina);
    log_info(logger, "Query <%d>: Se asigna el Marco: <%d> a la Página: <%d> perteneciente al - File: <%s> - Tag: <%s>", query_id, marco_libre, nro_pagina, file, tag);

    free(victima->file);
    free(victima->tag);
    victima->file = NULL;
    victima->tag = NULL;
    victima->modificado = false;
    victima->uso = false;
    victima->nro_pagina = -1;

    bitarray_clean_bit(memoria->bitarray_memoria, marco_libre);
    
    return marco_libre;
}

int algoritmo_de_reemplazo(int conexion_storage, t_log* logger, uint16_t query_id, char* file, char* tag, int nro_pagina){
    if(strcmp(ALGORITMO_REEMPLAZO, "LRU") == 0){
        return reemplazo_lru(conexion_storage, logger, query_id, file, tag, nro_pagina);
    }else if(strcmp(ALGORITMO_REEMPLAZO, "CLOCK-M") == 0){
        return reemplazo_clock(logger, conexion_storage, query_id, file, tag, nro_pagina);
    }else{
        log_error(logger, "Algoritmo de reemplazo no válido");
        return -1;
    }
}

t_memoria* inicializar_memoria(uint32_t TAM_MEMORIA, uint32_t BLOCK_SIZE, t_log* logger) {
    inicializar_lru();
    int bytes_necesarios = ceil((double)CANT_MARCOS / 8.0);

    t_memoria* memoria = malloc(sizeof(t_memoria));
    memoria->memoria_interna = malloc(TAM_MEMORIA);

    char* bitarray_buffer = calloc(bytes_necesarios, sizeof(char));

    memoria->bitarray_memoria = bitarray_create_with_mode(bitarray_buffer, bytes_necesarios, LSB_FIRST);

    log_info(logger, "Memoria inicializada con %d marcos (%d bytes de bitmap)", CANT_MARCOS, bytes_necesarios);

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


void enviar_pagina_al_storage(int conexion_storage, char* file, char* tag, int nro_pagina, void* contenido_pagina, uint32_t tam_bloque, uint8_t operacion, uint8_t query_id){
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
        //lo que sea
        agregar_a_paquete(paquete, &operacion, sizeof(uint8_t));
        agregar_a_paquete(paquete, &query_id, sizeof(uint8_t));

        enviar_paquete(paquete, conexion_storage);
        eliminar_paquete(paquete);
}

void enviar_pagina_desde_marco(int conexion_storage,char* file, char* tag, int nro_pagina, int nro_marco, t_log* logger, uint8_t query_id){
    char* pagina = malloc(TAM_BLOCK);
    memcpy(pagina, memoria->memoria_interna + (nro_marco * TAM_BLOCK), TAM_BLOCK);
    
    printf(COLOR_CIAN "=== Enviando pagina %d (marco %d) de %s:%s ===\n" COLOR_RESET, nro_pagina, nro_marco, file, tag);
    uint8_t operacion = 66;
    enviar_pagina_al_storage(conexion_storage,file, tag, nro_pagina, pagina, TAM_BLOCK, operacion, query_id);
    t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
    log_info(logger, "Respuesta recibida de storage: %d", r.ok);
    if (worker_chequear_rta_y_abort(fd_master, r, logger))
        return;
    //error si o no?
    free(pagina);
}


void pedir_pagina_al_storage(int conexion_storage, char* file, char* tag, int nro_pagina, uint8_t query_id){
    uint16_t op_pedir_pagina = 16;
    t_paquete* paquete = crear_paquete(op_pedir_pagina);
    int len_file = strlen(file) + 1;
    int len_tag = strlen(tag) + 1;
    agregar_a_paquete(paquete, &len_file, sizeof(int));
    agregar_a_paquete(paquete, file, len_file);
    agregar_a_paquete(paquete, &len_tag, sizeof(int));
    agregar_a_paquete(paquete, tag, len_tag);
    agregar_a_paquete(paquete, &nro_pagina, sizeof(int));
    agregar_a_paquete(paquete, &query_id, sizeof(uint8_t));
    enviar_paquete(paquete, conexion_storage);
    eliminar_paquete(paquete);
}

int escribir_contenido_en_memoria(t_log* logger, int conexion_storage, t_list* tabla_de_paginas, uint32_t direccion_logica, char* contenido, char* file, char* tag, uint16_t query_id) {
    int tamanio_contenido = strlen(contenido);
    int nro_pagina = obtener_nro_pagina(direccion_logica, TAM_BLOCK);
    int desplazamiento = obtener_desplazamiento(direccion_logica, TAM_BLOCK);
    int bytes_restantes = tamanio_contenido;

    char* ptr = contenido;
    bool hubo_page_fault = false;
    while (bytes_restantes > 0) {
        int bytes_disponibles = TAM_BLOCK - desplazamiento;
        if (bytes_disponibles > bytes_restantes)
            bytes_disponibles = bytes_restantes;
        //log_info(logger, COLOR_AMARILLO "DEBUG: Nro de pagina: %d" COLOR_RESET, nro_pagina);
        t_pagina* pagina = buscar_pagina(tabla_de_paginas, nro_pagina);
        if(pagina == NULL){
            log_info(logger, COLOR_AMARILLO "DEBUG: Pagina %d no encontrada" COLOR_RESET, nro_pagina);
            pagina = malloc(sizeof(t_pagina));
            pagina->nro_pagina = nro_pagina;
            pagina->nro_marco = -1;
            pagina->presencia = false;
            pagina->modificado = false;
            pagina->uso = false;
            list_add_sorted(tabla_de_paginas, pagina, compare_paginas);
            printf(COLOR_VERDE "Pagina %d insertada en tabla de paginas" COLOR_RESET, nro_pagina);
            //return NULL;
        }
        //log_info(logger, COLOR_AMARILLO "DEBUG: Pagina %d: %d" COLOR_RESET, nro_pagina, pagina->nro_marco);
        
        if (pagina == NULL || pagina->presencia == false) {
            hubo_page_fault = true;
            log_info(logger,COLOR_ROJO "Query <%d>: - Memoria Miss - File: <%s> - Tag: <%s> - Pagina: <%d>" COLOR_RESET, query_id, file, tag, nro_pagina);

            pedir_pagina_al_storage(conexion_storage, file, tag, nro_pagina, query_id);
            char buffer_bloque[TAM_BLOCK];
            recv(conexion_storage, buffer_bloque, TAM_BLOCK, MSG_WAITALL);
            
            t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
            if (worker_chequear_rta_y_abort(fd_master, r, logger))
                return 1;
                
            log_info(logger, "Pagina %d recibida del Storage", nro_pagina);
            int marco_libre = buscar_marco_libre(memoria->bitarray_memoria, logger);
            log_info(logger, "Marco libre: %d", marco_libre);
            
            if(marco_libre == -1){
                marco_libre = algoritmo_de_reemplazo(conexion_storage, logger, query_id, file, tag, nro_pagina);
            }
            
            tabla_de_marcos[marco_libre].nro_pagina = nro_pagina;
            memcpy(memoria->memoria_interna + marco_libre * TAM_BLOCK, buffer_bloque, TAM_BLOCK);
            bitarray_set_bit(memoria->bitarray_memoria, marco_libre);
            pagina->nro_marco = marco_libre;
            pagina->presencia = true;
            if(strcmp(ALGORITMO_REEMPLAZO, "LRU") == 0){
                actualizar_lru(marco_libre, file, tag, nro_pagina);
            }
            tabla_de_marcos[marco_libre].file = malloc(strlen(file) + 1);
            strcpy(tabla_de_marcos[marco_libre].file, file);
            tabla_de_marcos[marco_libre].tag = malloc(strlen(tag) + 1);
            strcpy(tabla_de_marcos[marco_libre].tag, tag);
            tabla_de_marcos[marco_libre].modificado = true;
            tabla_de_marcos[marco_libre].uso = true;
            log_info(logger, "Query <%d>: - Memoria Add - File: <%s> - Tag: <%s> - Pagina: <%d> - Marco: <%d>",query_id, file, tag, nro_pagina, marco_libre);
            log_info(logger,"Query <%d> : Se asigna el Marco: <%d> a la Página: <%d> perteneciente al - File: <%s> - Tag: <%s>", query_id, pagina->nro_marco, pagina->nro_pagina, file, tag);
        }
        void* destino = memoria->memoria_interna + pagina->nro_marco * TAM_BLOCK + desplazamiento;
        usleep(RETARDO_MEMORIA * 1000);
        memcpy(destino, ptr, bytes_disponibles);

        pagina->modificado = true;
        pagina->uso = true;
        if (strcmp(ALGORITMO_REEMPLAZO, "LRU") == 0 && hubo_page_fault == false) {
            actualizar_lru(pagina->nro_marco, file, tag, nro_pagina);
        }
        for(int i = 0; i < CANT_MARCOS; i++){
            if(tabla_de_marcos[i].nro_pagina == pagina->nro_pagina){
                tabla_de_marcos[i].modificado = true;
                tabla_de_marcos[i].uso = true;
                break;
            }
        }
        bytes_restantes -= bytes_disponibles;
        ptr += bytes_disponibles;
        nro_pagina++;
        desplazamiento = 0;
    }
    return 0;
}



char* leer_de_memoria(t_log* logger, int conexion_storage, t_list* tabla_de_paginas, uint32_t direccion_logica,uint32_t cantidad, char* file,char* tag, uint16_t query_id){
    char* resultado = malloc(cantidad + 1);
    char* write_ptr = resultado;

    int bytes_restantes = cantidad;
    int nro_pagina = obtener_nro_pagina(direccion_logica, TAM_BLOCK);
    int desplazamiento = obtener_desplazamiento(direccion_logica, TAM_BLOCK);
    bool hubo_page_fault = false;
    while (bytes_restantes > 0) {
        int bytes_disponibles = TAM_BLOCK - desplazamiento;
        if (bytes_disponibles > bytes_restantes)
            bytes_disponibles = bytes_restantes;

        //log_info(logger, COLOR_AMARILLO "DEBUG READ: Nro de pagina: %d" COLOR_RESET, nro_pagina);
        t_pagina* pagina = buscar_pagina(tabla_de_paginas, nro_pagina);
        if(pagina == NULL){
            log_info(logger, COLOR_AMARILLO "DEBUG: Pagina %d no encontrada" COLOR_RESET, nro_pagina);
            pagina = malloc(sizeof(t_pagina));
            pagina->nro_pagina = nro_pagina;
            pagina->nro_marco = -1;
            pagina->presencia = false;
            pagina->modificado = false;
            pagina->uso = false;
            list_add_sorted(tabla_de_paginas, pagina, compare_paginas);
            printf(COLOR_VERDE "Pagina %d insertada en tabla de paginas" COLOR_RESET, nro_pagina);
            //return NULL;
        }
        if (pagina->presencia == false) {
            hubo_page_fault = true;
            log_info(logger, COLOR_ROJO "Page fault en pagina %d — solicitando bloque al Storage (READ)" COLOR_RESET, nro_pagina);

            pedir_pagina_al_storage(conexion_storage, file, tag, nro_pagina, query_id);
            log_info(logger, "Pagina %d solicitada al Storage (READ)", nro_pagina);

            char buffer_bloque[TAM_BLOCK];
            recv(conexion_storage, buffer_bloque, TAM_BLOCK, MSG_WAITALL);

            t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
            if (!r.ok)
                return NULL;
            
            log_info(logger, "Pagina %d recibida del Storage (READ)", nro_pagina);

            int marco_libre = buscar_marco_libre(memoria->bitarray_memoria, logger);
            
            log_info(logger, "Marco libre (READ): %d", marco_libre);
            if(marco_libre == -1){
                marco_libre = algoritmo_de_reemplazo(conexion_storage, logger, query_id, file, tag, nro_pagina);
            }
            tabla_de_marcos[marco_libre].nro_pagina = nro_pagina;
            memcpy(memoria->memoria_interna + marco_libre * TAM_BLOCK, buffer_bloque, TAM_BLOCK);
            bitarray_set_bit(memoria->bitarray_memoria, marco_libre);

            pagina->nro_marco = marco_libre;
            pagina->presencia = true;
            if(strcmp(ALGORITMO_REEMPLAZO, "LRU") == 0){
                actualizar_lru(marco_libre, file, tag, nro_pagina);
            }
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
        usleep(RETARDO_MEMORIA * 1000);
        memcpy(write_ptr, origen, bytes_disponibles);

        pagina->uso = true;
        for(int i = 0; i < CANT_MARCOS; i++){
            if(tabla_de_marcos[i].nro_pagina == pagina->nro_pagina){
                tabla_de_marcos[i].uso = true;
                break;
            }
        }

        if (strcmp(ALGORITMO_REEMPLAZO, "LRU") == 0 && hubo_page_fault == false) {
            actualizar_lru(pagina->nro_marco, file, tag, nro_pagina);
        }
        bytes_restantes -= bytes_disponibles;
        write_ptr += bytes_disponibles;
        nro_pagina++;
        desplazamiento = 0;
        log_info(logger, "Query <%d>: - Memoria Add - File: <%s> - Tag: <%s> - Pagina: <%d> - Marco: <%d>",query_id, file, tag, nro_pagina, pagina->nro_marco);
        log_info(logger,"Query <%d> : Se asigna el Marco: <%d> a la Página: <%d> perteneciente al - File: <%s> - Tag: <%s>", query_id, pagina->nro_marco, pagina->nro_pagina, file, tag);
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
        pagina_destino->nro_marco = -1;
        pagina_destino->presencia = false;
        pagina_destino->modificado = false;
        pagina_destino->uso = false;
        list_add(tabla_destino->tabla_de_paginas, pagina_destino);
    }
    return tabla_destino;
}