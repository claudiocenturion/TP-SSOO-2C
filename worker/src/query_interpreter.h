#ifndef _QUERY_INTERPETER_
#define _QUERY_INTERPRETER_
#include <stdint.h>

typedef enum{
    CREATE,
    TRUNCATE,
    WRITE,
    READ,
    TAG,
    COMMIT,
    FLUSH,
    DELETE,
    END,
    QUERY_INFO
} Instrucciones;

typedef struct {
    uint8_t id_query;
    char* path_query;
}query;


void ejecutar_instrucciones(void);

#endif