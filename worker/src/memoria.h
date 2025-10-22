#ifndef _MEMORIA_
#define _MEMORIA_
#include <commons/bitarray.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <commons/log.h>
#include <math.h>


typedef struct {
    uint16_t nro_pagina;
    uint16_t nro_marco;
    bool presencia;    
    bool modificado;
    bool uso;
    bool validez;
}tabla_de_paginas;

typedef struct {
    char* memoria_interna;
    t_bitarray* bitarray_memoria;
}t_memoria;


int buscar_marco_libre(t_bitarray* bitarray_memoria, t_log* logger);
t_memoria* inicializar_memoria(uint32_t TAM_MEMORIA, uint32_t BLOCK_SIZE, t_log* logger);
tabla_de_paginas* buscar_pagina(t_memoria* memoria, uint16_t nro_pagina);
tabla_de_paginas* crear_tabla_de_paginas(uint16_t nro_pagina);
tabla_de_paginas* llenar_tabla_de_paginas(tabla_de_paginas* tabla_de_paginas);


#endif