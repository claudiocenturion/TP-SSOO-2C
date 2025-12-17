#ifndef _MEMORIA_
#define _MEMORIA_
#include <commons/bitarray.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <commons/log.h>
#include <math.h>
#include <commons/collections/list.h>
#include <utils/cliente.h>

typedef struct {
    int nro_marco;
    char* file;
    char* tag;
    int nro_pagina;
} t_entrada_lru;

typedef struct {
    uint16_t nro_pagina;
    int16_t nro_marco;
    bool presencia;    
    bool modificado;
    bool uso;
}t_pagina;

typedef struct {
    char* memoria_interna;
    t_bitarray* bitarray_memoria;
}t_memoria;

typedef struct {
    char* file;
    char* tag;
    uint16_t query_id;
    t_list* tabla_de_paginas;
}t_tabla;

typedef struct {
    char* file;
    char* tag;
    int16_t nro_pagina;
    bool modificado;
    bool uso;
}t_marco;

int buscar_marco_libre(t_bitarray* bitarray_memoria, t_log* logger);
t_memoria* inicializar_memoria(uint32_t TAM_MEMORIA, uint32_t BLOCK_SIZE, t_log* logger);
t_pagina* buscar_pagina(t_list* tabla_de_paginas, uint16_t nro_pagina);
t_list* llenar_tabla_de_paginas(t_list* tabla_de_paginas, uint16_t cantidad_paginas);
t_list* crear_tabla_de_paginas(void);
int obtener_nro_pagina(uint16_t direccion_logica,uint32_t BLOCK_SIZE);
int obtener_desplazamiento(uint16_t direccion_logica,uint32_t BLOCK_SIZE);
int escribir_contenido_en_memoria(t_log* logger, int conexion_storage, t_list* tabla_de_paginas, uint32_t direccion_logica, char* contenido, char* file, char* tag, uint16_t query_id);
char* leer_de_memoria(t_log* logger, int conexion_storage, t_list* tabla_de_paginas, uint32_t direccion_logica, uint32_t cantidad, char* file, char* tag, uint16_t query_id);
t_tabla* buscar_tabla_de_paginas_por_file_tag(char* file, char* tag);
t_tabla* duplicar_tabla_de_paginas(t_tabla* tabla_origen);
void enviar_pagina_desde_marco(int conexion_storage,char* file, char* tag, int nro_pagina, int nro_marco, t_log* logger, uint8_t query_id);
void enviar_pagina_al_storage(int conexion_storage, char* file, char* tag, int nro_pagina, void* contenido_pagina, uint32_t tam_bloque, uint8_t operacion, uint8_t query_id);
int reemplazo_clock(t_log* logger, int conexion_storage, uint16_t query_id, char* file, char* tag, int nro_pagina);
int reemplazo_lru(int conexion_storage, t_log* logger, uint16_t query_id, char* file, char* tag, int nro_pagina);
int algoritmo_de_reemplazo(int conexion_storage, t_log* logger, uint16_t query_id, char* file, char* tag, int nro_pagina);
void pedir_pagina_al_storage(int conexion_storage, char* file, char* tag, int nro_pagina, uint8_t query_id);
#endif