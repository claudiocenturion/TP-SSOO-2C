#include "query_interpreter.h"
#include <stdio.h>
#include <stdlib.h>

void leer_archivo_query(const char* path) {
    FILE* archivo = fopen(path, "r");
    if (archivo == NULL) {
        perror("No se pudo abrir el archivo de query");
        return;
    }

    char linea[256];
    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        printf("%s", linea);
    }

    fclose(archivo);
}

void ejecutar_instrucciones();