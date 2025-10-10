#include "query_interpreter.h"
#include <stdio.h>
#include <stdlib.h>
#include <commons/collections/list.h>
#include <sys/file.h>
#include <string.h>
#include <unistd.h>

#define MAX_LINE 256
void leer_archivo_query(query* q) {
    FILE* archivo = fopen(q->path_query, "r");
    if (archivo == NULL) {
        printf("No se pudo abrir el archivo de query: %s\n", q->path_query);
        return;
    }

    printf("== Iniciando ejecución de QUERY (id=%d) ==\n\n", q->id_query);

    char linea[MAX_LINE];
    int linea_actual = 0;

    while (fgets(linea, sizeof(linea), archivo)) {
        linea[strcspn(linea, "\n")] = '\0'; // quitar salto de línea

        if (strlen(linea) == 0)
            continue; // ignorar líneas vacías

        linea_actual++;
        printf("Línea %d -> Ejecutando: %s\n", linea_actual, linea);

        // obtener comando principal
        char comando[MAX_LINE];
        sscanf(linea, "%s", comando);

        if (strcmp(comando, "CREATE") == 0)
            printf("  > Creando recurso...\n");
        else if (strcmp(comando, "TRUNCATE") == 0)
            printf("  > Truncando recurso...\n");
        else if (strcmp(comando, "WRITE") == 0)
            printf("  > Escribiendo en recurso...\n");
        else if (strcmp(comando, "FLUSH") == 0)
            printf("  > Flusheando...\n");
        else if (strcmp(comando, "COMMIT") == 0)
            printf("  > Commit realizado.\n");
        else if (strcmp(comando, "READ") == 0)
            printf("  > Leyendo datos...\n");
        else if (strcmp(comando, "TAG") == 0)
            printf("  > Etiquetando recurso...\n");
        else if (strcmp(comando, "DELETE") == 0)
            printf("  > Borrando recurso...\n");
        else if (strcmp(comando, "END") == 0) {
            printf("  > Fin de ejecución.\n");
            break;
        } else
            printf("  > Comando desconocido.\n");

        // Retardo de 1 segundo entre cada instrucción
        sleep(1);
        q->pc++; // avanzar el program counter
    }

    printf("\n== Ejecución finalizada (PC=%d) ==\n", q->pc);

    fclose(archivo);
}

void ejecutar_instrucciones();

/*void leer_archivo_query(const char* path) {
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

void ejecutar_instrucciones();*/