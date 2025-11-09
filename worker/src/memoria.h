#ifndef _MEMORIA_
#define _MEMORIA_
#include <commons/bitarray.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <commons/log.h>
#include <math.h>
#include <commons/collections/list.h>

typedef struct {
    uint16_t nro_pagina;
    uint16_t nro_marco;
    bool presencia;    
    bool modificado;
    bool uso;
}t_pagina;

typedef struct {
    char* memoria_interna;
    t_bitarray* bitarray_memoria;
}t_memoria;

typedef struct {
    uint16_t query_id;
    t_list* tabla_de_paginas;
}t_tabla;

int buscar_marco_libre(t_bitarray* bitarray_memoria, t_log* logger);
t_memoria* inicializar_memoria(uint32_t TAM_MEMORIA, uint32_t BLOCK_SIZE, t_log* logger);
t_pagina* buscar_pagina(t_memoria* memoria, uint16_t nro_pagina);
t_list* llenar_tabla_de_paginas(t_list* tabla_de_paginas, uint16_t cantidad_paginas);
t_list* crear_tabla_de_paginas(void);
int obtener_nro_pagina(uint16_t direccion_logica,uint32_t BLOCK_SIZE);


#endif