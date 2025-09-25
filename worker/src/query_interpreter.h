#ifndef _QUERY_INTERPETER_
#define _QUERY_INTERPRETER_

typedef enum{
    CREATE,
    TRUNCATE,
    WRITE,
    READ,
    TAG,
    COMMIT,
    FLUSH,
    DELETE,
    END
} Instrucciones;



void ejecutar_instrucciones();

#endif