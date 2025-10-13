#ifndef _MEMORIA_
#define _MEMORIA_

typedef struct {
    uint16_t nro_pagina;
    uint16_t nro_marco;
    bool presencia;    
    bool modificado;
    bool uso;
    bool validez;
}tabla_de_paginas;


#endif