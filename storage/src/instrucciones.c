#include "instrucciones.h"
#include "file_system.h"
#include "hash.h"
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <commons/log.h>
#include <errno.h>

#define COLOR_RESET   "\033[0m"
#define COLOR_ROJO    "\033[1;31m"
#define COLOR_VERDE   "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN    "\033[1;36m"
extern int RETARDO_ACCESO_BLOQUE;
extern t_log* logger;
extern char* PUNTO_MONTAJE;
extern uint32_t BLOCK_SIZE;
//t_bitarray* bitmap; 
#define PHYSICAL_PATH "/home/claudio/storage/physical_blocks"

// Crear un nuevo File:Tag
void crear_file_tag(char* file, char* tag) {
    char path_file[256];
    char path_tag[512];
    char path_metadata[512];
    char path_logical[512];

    
    chdir(PUNTO_MONTAJE); //estamos parados aca: /home/utnso/storage
    chdir("files");// ahora aca /home/utnso/storage/files

    
    sprintf(path_file, "%s", file); //armamos la cadena con el archivo que nos llega
    mkdir(path_file, 0777); //creamos la carpeta

    // 3️ Crear carpeta del tag
    sprintf(path_tag, "%s/%s", path_file, tag);
    mkdir(path_tag, 0777);//creamos el tag dentro de la carpeta


    sprintf(path_metadata, "%s/metadata.config", path_tag);
    FILE* metadata = fopen(path_metadata, "w");
    if (!metadata) {
        log_error(logger, "Error al crear metadata de %s:%s", file, tag);
        return;
    }

    fprintf(metadata,"TAMANIO=0\n""BLOCKS=[]\n""ESTADO=WORK_IN_PROGRESS\n");
    fclose(metadata);

 
    sprintf(path_logical, "%s/logical_blocks", path_tag);
    mkdir(path_logical, 0777);

    log_info(logger, "CREATE -> File: %s | Tag: %s creado correctamente", file, tag);
}

char* leer_bloque_logico(const char* file, const char* tag, int nro_bloque_logico, t_log* logger) {

    char metadata_path[512];
    sprintf(metadata_path, "/home/claudio/storage/files/%s/%s/metadata.config", file, tag);

    t_config* meta = config_create(metadata_path);
    if (!meta) {
        log_error(logger, "No se pudo abrir %s", metadata_path);
        return NULL;
    }
    char** bloques = config_get_array_value(meta, "BLOCKS");
    if (!bloques[nro_bloque_logico]) {
        log_error(logger, "Bloque logico %d no encontrado en %s", nro_bloque_logico, metadata_path);
        config_destroy(meta);
        return NULL;
    }

    int bloque_fisico = atoi(bloques[nro_bloque_logico]);
    log_info(logger, "Leyendo bloque logico %d fisico %d", nro_bloque_logico, bloque_fisico);


    char bloque_path[512];
    sprintf(bloque_path, "%s/block%04d.dat", PHYSICAL_PATH, bloque_fisico);
    usleep(RETARDO_ACCESO_BLOQUE * 1000);
    FILE* f = fopen(bloque_path, "rb");
    if (!f) {
        log_error(logger, "No se pudo abrir bloque fisico %s", bloque_path);
        config_destroy(meta);
        return NULL;
    }

    char* buffer = malloc(BLOCK_SIZE + 1);
    memset(buffer, '0', BLOCK_SIZE + 1);
    fread(buffer, 1, BLOCK_SIZE, f);
    fclose(f);

    log_info(logger, "Bloque leido correctamente (%s)", bloque_path);

    config_destroy(meta);
    for (int i = 0; bloques[i] != NULL; i++) free(bloques[i]);
    free(bloques);

    return buffer;
}

void modificar_tamanio(char* file, char* tag, uint32_t tamanio_nuevo) {

    // Validación básica: múltiplo del tamaño de bloque
    if (tamanio_nuevo % BLOCK_SIZE != 0) {
        log_error(logger, "TRUNCATE: tamanio %u no es multiplo de BLOCK_SIZE (%u)",tamanio_nuevo, BLOCK_SIZE);
        return;
    }

    char metadata_path[512];
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config",
            PUNTO_MONTAJE, file, tag);

    t_config* meta = config_create(metadata_path);
    if (!meta) {
        log_error(logger, "TRUNCATE: no se pudo abrir metadata %s", metadata_path);
        return;
    }

    // Tamaño actual
    uint32_t tamanio_actual = (uint32_t) config_get_int_value(meta, "TAMANIO");

    // Levantamos los bloques actuales a una lista
    char** bloques_array = config_get_array_value(meta, "BLOCKS");
    t_list* bloques = list_create();

    if (bloques_array != NULL) {
        for (int i = 0; bloques_array[i] != NULL; i++) {
            list_add(bloques, strdup(bloques_array[i]));
            free(bloques_array[i]);
        }
        free(bloques_array);
    }

    int cant_bloques_actual = list_size(bloques);
    int cant_bloques_nueva = (tamanio_nuevo / BLOCK_SIZE);

    char logical_dir[512];
    sprintf(logical_dir, "%s/files/%s/%s/logical_blocks", PUNTO_MONTAJE, file, tag);
    mkdir(logical_dir, 0777);   // por las dudas

    // achicamos
    if (cant_bloques_nueva < cant_bloques_actual) {
        for (int i = cant_bloques_actual - 1; i >= cant_bloques_nueva; i--) { // va desde el ultimo bloque logico que sobra hacia atras 
            char* str_bloque = list_remove(bloques, i);
            int nro_fisico = atoi(str_bloque);

            char logical_path[512];
            sprintf(logical_path, "%s/%06d.dat", logical_dir, i);

            if (unlink(logical_path) == 0) {
                log_info(logger, "Hard link eliminado: %s (bloque logico %d -> fisico %d)", logical_path, i, nro_fisico);
            }

            // Si el bloque físico no es el 0, ver si queda sin referencias
            if (nro_fisico != 0) {
                char physical_path[512];
                sprintf(physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, nro_fisico);

                struct stat st;
                if (stat(physical_path, &st) == 0) {
                    // si solo queda el propio archivo físico (nlink == 1), ya no lo referencia ningun bloque logico
                    if (st.st_nlink == 1) {
                        bitarray_clean_bit(bitmap, nro_fisico);
                        log_info(logger, "Bloque fisico liberado (por truncate): %d", nro_fisico);
                    }
                }
            }

            free(str_bloque);
        }
    }

    if (cant_bloques_nueva > cant_bloques_actual) {
        char physical0_path[512];
        sprintf(physical0_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, 0);

        for (int i = cant_bloques_actual; i < cant_bloques_nueva; i++) {

            list_add(bloques, strdup("0"));

            char logical_path[512];
            sprintf(logical_path, "%s/%06d.dat", logical_dir, i);

            if (link(physical0_path, logical_path) < 0) {
                perror("Error creando hardlink de bloque logico a bloque fisico 0");
            } else {
                log_info(logger, "TRUNCATE: bloque logico %d creado apuntando a fisico 0", i);
            }
        }
    }

    char tamanio_str[32];
    sprintf(tamanio_str, "%u", tamanio_nuevo);
    config_set_value(meta, "TAMANIO", tamanio_str);

    char* bloques_str = generar_string_lista(bloques);
    config_set_value(meta, "BLOCKS", bloques_str);

    config_save(meta);
    guardar_bitmap(PUNTO_MONTAJE, logger);
    log_info(logger, "TRUNCATE: bitmap persistido en disco");
    log_info(logger, "File Truncado %s:%s - Tamaño anterior: %u - Tamaño nuevo: %u", file, tag, tamanio_actual, tamanio_nuevo);

    free(bloques_str);
    list_destroy_and_destroy_elements(bloques, free);
    config_destroy(meta);
}


int enviar_bloque_a_worker(int socket_worker, const char* file, const char* tag, uint16_t nro_logico, t_log* logger) 
{
    log_info(logger, "Storage: solicitando el bloque logico %d", nro_logico);

    
    char* contenido = obtener_o_crear_bloque_logico((char*)file, (char*)tag, nro_logico);

    if (contenido == NULL) {
        //quiro hacer un send de todos 0s para que el worker sepa que no hay contenido
        char* contenido_0s = malloc(BLOCK_SIZE);
        memset(contenido_0s, '0', BLOCK_SIZE);
        int enviados = send(socket_worker, contenido_0s, BLOCK_SIZE, 0);
        log_error(logger, "No se pudo obtener el bloque logico %d para %s/%s", nro_logico, file, tag);
        return -1;
    }

    
    int tamanio_bloque = BLOCK_SIZE; 
    int enviados = send(socket_worker, contenido, tamanio_bloque, 0);

    if (enviados <= 0) {
        log_error(logger, "Error enviando bloque logico %d al Worker", nro_logico);
    } else {
        log_info(logger, "Bloque logico %d (%d bytes) enviado correctamente al Worker", nro_logico, enviados);
    }

    
    free(contenido);
    return 0;
}

/*
char* obtener_o_crear_bloque_logico(char* file, char* tag, uint16_t nro_logico) {

    char metadata_path[512];
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config", PUNTO_MONTAJE, file, tag);

    t_config* metadata = config_create(metadata_path);
    if (!metadata) {
        log_error(logger, "No se pudo abrir metadata de %s:%s", file, tag);
        return NULL;
    }

    t_list* bloques = config_get_array_value(metadata, "BLOCKS");
    int cant_bloques = list_size(bloques);

    int bloque_fisico = -1;

    if (nro_logico < cant_bloques) {
        char* str = list_get(bloques, nro_logico);
        bloque_fisico = atoi(str);
    }

    else {

        bloque_fisico = buscar_bloque_libre();
        if (bloque_fisico < 0) {
            log_error(logger, "No hay bloques fisicos libres");
            config_destroy(metadata);
            return NULL;
        }
        bitarray_set_bit(bitmap, bloque_fisico);

        char nuevo_bloque[16];
        sprintf(nuevo_bloque, "%d", bloque_fisico);
        list_add(bloques, strdup(nuevo_bloque));
        config_set_value(metadata, "BLOCKS", generar_string_lista(bloques));
        config_save(metadata);

        inicializar_bloque_fisico(bloque_fisico);

        char logical_path[512];
        sprintf(logical_path, "%s/files/%s/%s/logical_blocks/%06d.dat", PUNTO_MONTAJE, file, tag, nro_logico);

        char logical_carpeta[512];
        sprintf(logical_carpeta, "%s/files/%s/%s/logical_blocks",  PUNTO_MONTAJE, file, tag);
        mkdir(logical_carpeta, 0777);

        char physical_path[512];
        sprintf(physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, bloque_fisico);

        if (link(physical_path, logical_path) < 0) {
            perror("Error creando hardlink bloque logicooooooooooo");
        }

        log_info(logger, "Nuevo bloque logico %d creado y linkeado al fisico %d", nro_logico, bloque_fisico);
    }

    // leer el bloque fisico
    char* contenido = leer_bloque_fisico(bloque_fisico);

    config_destroy(metadata);
    list_destroy_and_destroy_elements(bloques, free);

    return contenido;
}*/
 

char* obtener_o_crear_bloque_logico(char* file, char* tag, uint16_t nro_logico) {

    char metadata_path[512];
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config", PUNTO_MONTAJE, file, tag);

    t_config* metadata = config_create(metadata_path);
    if (!metadata) {
        log_error(logger, "No se pudo abrir metadata de %s:%s", file, tag);
        return NULL;
    }

    char** bloques_array = config_get_array_value(metadata, "BLOCKS");
    t_list* bloques = list_create();
    if (bloques_array != NULL) {
        for (int i = 0; bloques_array[i] != NULL; i++) {
            list_add(bloques, strdup(bloques_array[i])); // copiams los valores del array blocks en una lista
            free(bloques_array[i]);
        }
        free(bloques_array);
    }

    int cant_bloques = list_size(bloques);

    // Si el bloque logico no existe, es error (WRITE fuera de rango)
    if (nro_logico >= cant_bloques) {
        log_error(logger, "obtener_o_crear_bloque_logico: bloque logico %d fuera de rango (cant=%d)", nro_logico, cant_bloques);
        list_destroy_and_destroy_elements(bloques, free);
        config_destroy(metadata);
        return NULL;
    }

    char* str = list_get(bloques, nro_logico);
    int bloque_fisico = atoi(str);


    if (bloque_fisico == 0) {
    int nuevo_bloque = buscar_bloque_libre();
    if (nuevo_bloque < 0) {
        log_error(logger, "No hay bloques fisicos libres");
        list_destroy_and_destroy_elements(bloques, free);
        config_destroy(metadata);
        return NULL;
    }

    bitarray_set_bit(bitmap, nuevo_bloque);
    guardar_bitmap(PUNTO_MONTAJE, logger);

    inicializar_bloque_fisico(nuevo_bloque);

    // actualizar metadata BLOCKS
    char nuevo_str[16];
    sprintf(nuevo_str, "%d", nuevo_bloque);

    char* viejo = list_replace(bloques, nro_logico, strdup(nuevo_str));
    free(viejo);

    char* blocks_str = generar_string_lista(bloques);
    config_set_value(metadata, "BLOCKS", blocks_str);
    config_save(metadata);
    free(blocks_str);

    // relink lógico -> físico nuevo
    char logical_path[512];
    sprintf(logical_path, "%s/files/%s/%s/logical_blocks/%06d.dat", PUNTO_MONTAJE, file, tag, nro_logico);

    unlink(logical_path);

    char physical_path[512];
    sprintf(physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, nuevo_bloque);

    if (link(physical_path, logical_path) < 0) {
        perror("Error creando hardlink");
    }

    log_info(logger, "Bloque logico %d de %s:%s se reasigna de fisico 0 a %d", nro_logico, file, tag, nuevo_bloque);

    bloque_fisico = nuevo_bloque;
}



    char* contenido = leer_bloque_fisico(bloque_fisico);

    config_destroy(metadata);
    list_destroy_and_destroy_elements(bloques, free);

    return contenido;
}


/*int obtener_bloque_fisico_libre() {
    int max_bits = bitarray_get_max_bit(bitmap);

    for (int i = 0; i < max_bits; i++) {
        if (!bitarray_test_bit(bitmap, i)) {
            return i; // libre
        }
    }
    return -1; // no hay espacio
}*/
void inicializar_bloque_fisico(int nro_bloque) {

    char path[512];
    sprintf(path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, nro_bloque);

    FILE* bloque = fopen(path, "w");
    if (!bloque) return;

    int tamanio_block = BLOCK_SIZE;
    char buffer[tamanio_block];
    memset(buffer, '0', BLOCK_SIZE);
    //memset(buffer, '0', BLOCK_SIZE);
    fwrite(buffer, BLOCK_SIZE, 1, bloque);

    fclose(bloque);
}

char* leer_bloque_fisico(int nro_bloque) {

    char path[512];
    sprintf(path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, nro_bloque);
    usleep(RETARDO_ACCESO_BLOQUE * 1000);
    FILE* f = fopen(path, "r");
    if (!f) return NULL;

    char* buffer = malloc(BLOCK_SIZE);
    fread(buffer, BLOCK_SIZE, 1, f);

    fclose(f);
    return buffer;
}

char* generar_string_lista(t_list* lista) {
    // 1) Calcular tamaño necesario
    size_t total = 2; // '[' y ']'
    int cant = list_size(lista);

    for (int i = 0; i < cant; i++) {
        char* elem = list_get(lista, i);
        total += strlen(elem);  // el número
        if (i < cant - 1)
            total += 1;         // la coma
    }
    total += 1; // '\0'

    // 2) Reservar memoria
    char* buffer = malloc(total);
    if (!buffer) return NULL;

    // 3) Construir el string
    char* p = buffer;
    *p++ = '[';

    for (int i = 0; i < cant; i++) {
        char* elem = list_get(lista, i);
        size_t len = strlen(elem);
        memcpy(p, elem, len);
        p += len;

        if (i < cant - 1) {
            *p++ = ',';
        }
    }

    *p++ = ']';
    *p   = '\0';

    return buffer;
}



/*char* generar_lista_blocks(char** blocks)
{
    // contar elementos
    int count = 0;
    while (blocks[count] != NULL)
        count++;

    // asumamos máximo 4096 bloques, sobra con 32KB
    char* result = malloc(32768);
    result[0] = '\0';

    strcat(result, "[");

    for (int i = 0; i < count; i++) {
        strcat(result, blocks[i]);
        if (i < count - 1)
            strcat(result, ",");
    }

    strcat(result, "]");

    return result;  // el caller debe free()
}


void escribir_bloque_logico(char* file, char* tag, uint16_t nro_logico,
                            char* contenido, t_log* logger)
{
    char metadata_path[512];
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config",
            PUNTO_MONTAJE, file, tag);

    t_config* metadata = config_create(metadata_path);
    if (!metadata) {
        log_error(logger, "No se pudo abrir metadata de %s/%s", file, tag);
        return;
    }

    // Leer array de bloques físicos
    char** blocks = config_get_array_value(metadata, "BLOCKS");
    int bloque_fisico = atoi(blocks[nro_logico]);

    // ============================================================
    //  ⚠️ SI APUNTA A block0000.dat → REASIGNARLO AUTOMÁTICAMENTE
    // ============================================================
    if (bloque_fisico == 0) {
        log_info(logger, "Bloque lógico %d apunta a block0000 → reasignando...",
                 nro_logico);

        int nuevo_bloque = buscar_bloque_libre();
        if (nuevo_bloque < 0) {
            log_error(logger, "No hay bloques libres para reasignar");
            config_destroy(metadata);
            return;
        }

        ocupar_bloque(nuevo_bloque);

        // Reemplazar el bloque físico en el array
        char* nuevo_bloque_str = malloc(16);
        sprintf(nuevo_bloque_str, "%d", nuevo_bloque);
        blocks[nro_logico] = nuevo_bloque_str;

        // Guardar lista actualizada en metadata
        char* lista_final = generar_lista_blocks(blocks);
        config_set_value(metadata, "BLOCKS", lista_final);
        config_save(metadata);

        log_info(logger, "Reasignado: el bloque lógico %d ahora usa block%04d.dat",
                 nro_logico, nuevo_bloque);

        free(lista_final);
        bloque_fisico = nuevo_bloque;

        // Actualizar link lógico → físico
        char logical_path_tmp[512];
        sprintf(logical_path_tmp,
                "%s/files/%s/%s/logical_blocks/%06d.dat",
                PUNTO_MONTAJE, file, tag, nro_logico);

        char physical_path_tmp[512];
        sprintf(physical_path_tmp,
                "%s/physical_blocks/block%04d.dat",
                PUNTO_MONTAJE, nuevo_bloque);

        unlink(logical_path_tmp);
        link(physical_path_tmp, logical_path_tmp);
    }

    // ============================================================
    //  YA ES SEGURO ESCRIBIR EN EL BLOQUE LÓGICO
    // ============================================================

    char logical_path[512];
    sprintf(logical_path,
            "%s/files/%s/%s/logical_blocks/%06d.dat",
            PUNTO_MONTAJE, file, tag, nro_logico);

    // Crear buffer BLOCK_SIZE inicializado en 0
    char buffer[BLOCK_SIZE];
    memset(buffer, 0, BLOCK_SIZE);

    // Copiar contenido (máx BLOCK_SIZE)
    size_t len = strlen(contenido);
    if (len > BLOCK_SIZE) len = BLOCK_SIZE;
    memcpy(buffer, contenido, len);

    usleep(RETARDO_ACCESO_BLOQUE * 1000);

    FILE* f = fopen(logical_path, "wb");
    if (!f) {
        log_error(logger, "No se pudo abrir bloque lógico %s", logical_path);
        config_destroy(metadata);
        return;
    }

    fwrite(buffer, 1, BLOCK_SIZE, f);
    fclose(f);

    log_info(logger, "Bloque lógico %d escrito correctamente → físico block%04d.dat",
             nro_logico, bloque_fisico);

    config_destroy(metadata);
}*/

void escribir_bloque_logico(char* file, char* tag, uint16_t nro_logico, char* contenido, t_log* logger) {
    char metadata_path[512];
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config", PUNTO_MONTAJE, file, tag);

    t_config* metadata = config_create(metadata_path);
    if (!metadata) {
        log_error(logger, "No se pudo abrir metadata de %s:%s", file, tag);
        return;
    }

    // Ruta del bloque lógico
    char logical_path[512];
    sprintf(
        logical_path,
        "%s/files/%s/%s/logical_blocks/%06d.dat",
        PUNTO_MONTAJE, file, tag, nro_logico
    );

    // Siempre escribir exactamente 128 bytes
    
    // Crear buffer de 128 bytes y rellenarlo con 0
    int tamanio_block = BLOCK_SIZE;
    char buffer[tamanio_block];
    memset(buffer, '0', BLOCK_SIZE);

    // Copiar contenido al inicio del bloque (hasta 128 bytes)
    size_t len = strlen(contenido);
    printf("len: %zu\n", len);
    if (len > BLOCK_SIZE) len = BLOCK_SIZE;  // evitar overflow
    memcpy(buffer, contenido, len);
    //memcpy(buffer, contenido, BLOCK_SIZE);

    // Abrir archivo en modo binario (IMPORTANTE)
    usleep(RETARDO_ACCESO_BLOQUE * 1000);
    FILE* bloque = fopen(logical_path, "wb");
    if (!bloque) {
        log_error(logger, "No se pudo abrir el bloque logico %s", logical_path);
        return;
    }

    // Escribir SIEMPRE 128 bytes exactos
    fwrite(buffer, 1, BLOCK_SIZE, bloque);
    fclose(bloque);

    log_info(logger, "Bloque logico %d escrito correctamente (%d bytes)", nro_logico, BLOCK_SIZE);
}



int flush_bloque_logico(const char* file, const char* tag, uint16_t nro_logico, const void* buffer, t_log* logger, uint8_t operacion) {

    char metadata_path[512];
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config", PUNTO_MONTAJE, file, tag);

    t_config* meta = config_create(metadata_path);
    if (!meta) {
        log_error(logger, "FLUSH: no se pudo abrir metadata %s", metadata_path);
        return -1;
    }

    if (operacion == 91) {
        char* estado = config_get_string_value(meta, "ESTADO");
        if (strcmp(estado, "COMMITED") == 0) {
            log_info(logger, "FLUSH: File:Tag %s:%s en estado COMMITED, no se persisten cambios", file, tag);
            config_destroy(meta);
            return -1;
        }
    }

    char** bloques_array = config_get_array_value(meta, "BLOCKS");
    t_list* bloques = list_create();

    if (bloques_array != NULL) {
        for (int i = 0; bloques_array[i] != NULL; i++) {
            list_add(bloques, strdup(bloques_array[i]));
            free(bloques_array[i]);
        }
        free(bloques_array);
    }

    int cant_bloques = list_size(bloques);

    if (nro_logico >= cant_bloques) {
        log_error(logger, "FLUSH: bloque logico %d fuera de rango para %s:%s (cant=%d)", nro_logico, file, tag, cant_bloques);
        list_destroy_and_destroy_elements(bloques, free);
        config_destroy(meta);
        return -1;
    }

    char* str_bloque = list_get(bloques, nro_logico);
    int bloque_fisico = atoi(str_bloque);

    char physical_path[512];
    sprintf(physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, bloque_fisico);

    struct stat st;
    if (stat(physical_path, &st) < 0) {
        perror("FLUSH: stat bloque fisico");
        list_destroy_and_destroy_elements(bloques, free);
        config_destroy(meta);
        return -2;
    }

    // ============================
    // 🔍 NUEVO: Leer contenido actual y comparar
    // ============================

    void* contenido_actual = malloc(BLOCK_SIZE);
    FILE* fr = fopen(physical_path, "rb");
    if (!fr) {
        perror("FLUSH: fopen read");
        free(contenido_actual);
        list_destroy_and_destroy_elements(bloques, free);
        config_destroy(meta);
        return -1;
    }

    fread(contenido_actual, 1, BLOCK_SIZE, fr);
    fclose(fr);

    int es_igual = (memcmp(contenido_actual, buffer, BLOCK_SIZE) == 0);
    free(contenido_actual);

    if (es_igual) {
        log_info(logger, "FLUSH: contenido igual en %s:%s L=%d F=%d, no se escribe ni hace COW",
                 file, tag, nro_logico, bloque_fisico);

        list_destroy_and_destroy_elements(bloques, free);
        config_destroy(meta);
        return 0;
    }

    // ============================
    // SI ES DISTINTO → decidir si directo o COW
    // ============================

    int puede_escribir_directo = (st.st_nlink <= 2);

    if (puede_escribir_directo) {
        FILE* f = fopen(physical_path, "r+");
        if (!f) {
            perror("FLUSH: fopen directo");
        } else {
            usleep(RETARDO_ACCESO_BLOQUE * 1000);
            fwrite(buffer, 1, BLOCK_SIZE, f);
            fclose(f);
            log_info(logger, "FLUSH: %s:%s bloque logico %d escrito directamente en fisico %d",
                     file, tag, nro_logico, bloque_fisico);
        }
    } else {
        // Copy On Write
        int nuevo_bloque = buscar_bloque_libre();
        log_info(logger, COLOR_MAGENTA "FLUSH: nuevo bloque fisico %d" COLOR_RESET, nuevo_bloque);
        if (nuevo_bloque < 0) {
            log_error(logger, "FLUSH: no hay bloques fisicos libres para COW en %s:%s", file, tag);
            list_destroy_and_destroy_elements(bloques, free);
            config_destroy(meta);
            return -3;
        }

        bitarray_set_bit(bitmap, nuevo_bloque);

        char nuevo_physical_path[512];
        sprintf(nuevo_physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, nuevo_bloque);

        FILE* f = fopen(nuevo_physical_path, "w");
        if (!f) {
            perror("FLUSH: fopen nuevo fisico");
            bitarray_clean_bit(bitmap, nuevo_bloque);
            list_destroy_and_destroy_elements(bloques, free);
            config_destroy(meta);
            return -1;
        }
        fwrite(buffer, 1, BLOCK_SIZE, f);
        fclose(f);

        char logical_path[512];
        sprintf(logical_path, "%s/files/%s/%s/logical_blocks/%06d.dat", PUNTO_MONTAJE, file, tag, nro_logico);

        unlink(logical_path);

        if (link(nuevo_physical_path, logical_path) < 0) {
            perror("FLUSH: link COW");
        }

        char nuevo_str[16];
        sprintf(nuevo_str, "%d", nuevo_bloque);
        char* viejo = list_replace(bloques, nro_logico, strdup(nuevo_str));
        free(viejo);

        char* blocks_str = generar_string_lista(bloques);
        config_set_value(meta, "BLOCKS", blocks_str);
        config_save(meta);
        free(blocks_str);

        log_info(logger, "FLUSH: COW en %s:%s bloque logico %d, fisico %d -> %d",
                 file, tag, nro_logico, bloque_fisico, nuevo_bloque);
    }

    list_destroy_and_destroy_elements(bloques, free);
    config_destroy(meta);
    return 0;
}




/*void modificar_tamanio(char* file, char* tag, uint32_t nuevo_tamanio) {
    char metadata_path[512];
    char bitmap [512] = "/home/utnso/storage/bitmap.bin";
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config", PUNTO_MONTAJE, file, tag);

    t_config* metadata = config_create(metadata_path);
    if (!metadata) {
        perror("No se pudo abrir metadata.config");
        return;
    }

    uint32_t tamanio_actual = config_get_int_value(metadata, "TAMAÑO");

    // Cargar bloques actuales
    char** bloques_actuales = config_get_array_value(metadata, "BLOCKS");
    int cantidad_actual = 0;
    for (int i = 0; bloques_actuales[i] != NULL; i++) cantidad_actual++;

    uint32_t cantidad_nueva = (nuevo_tamanio + BLOCK_SIZE - 1) / BLOCK_SIZE;

    printf("TRUNCATE: de %d bloques a %d bloques\n", cantidad_actual, cantidad_nueva);

    if (cantidad_nueva > cantidad_actual) {
        // Aumentar tamaño → agregar bloques
        int bloques_a_agregar = cantidad_nueva - cantidad_actual;

        // Abrir bitmap
        FILE* f_bitmap = fopen(bitmap, "r+");
        struct stat st;
        stat(bitmap, &st);
        char* data = malloc(st.st_size);
        fread(data, 1, st.st_size, f_bitmap);
        t_bitarray* bitmap = bitarray_create_with_mode(data, st.st_size, LSB_FIRST);

        // Buscar bloques libres
        for (int i = 0; i < bloques_a_agregar; i++) {
            int bloque_libre = -1;
            for (int j = 0; j < bitarray_get_max_bit(bitmap); j++) {
                if (!bitarray_test_bit(bitmap, j)) {
                    bloque_libre = j;
                    bitarray_set_bit(bitmap, j);
                    break;
                }
            }
            if (bloque_libre == -1) {
                printf("No hay bloques libres!\n");
                break;
            }

            // Crear hardlink
            char bloque_fisico[512];
            sprintf(bloque_fisico, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, bloque_libre);

            char bloque_logico[512];
            sprintf(bloque_logico, "%s/files/%s/%s/logical_blocks/%06d.dat",
                    PUNTO_MONTAJE, file, tag, cantidad_actual + i);

            link(bloque_fisico, bloque_logico);
            printf("Hardlink creado: %s -> %s\n", bloque_logico, bloque_fisico);
        }

        rewind(f_bitmap);
        fwrite(bitmap->bitarray, 1, st.st_size, f_bitmap);
        fclose(f_bitmap);
        bitarray_destroy(bitmap);
        free(data);
    }

    // Actualizar tamaño
    config_set_value(metadata, "TAMAÑO", string_itoa(nuevo_tamanio));
    config_save(metadata);
    config_destroy(metadata);

    printf("Metadata actualizada correctamente.\n");
}*/

void ejecutar_tag(char* origen_file, char* origen_tag, char* destino_file, char* destino_tag) {
    char origen_path[512];
    char destino_path[512];
    char origen_meta[512];
    char destino_meta[512];
    char origen_logical[512];
    char destino_logical[512];

    // Rutas origen
    sprintf(origen_path, "%s/files/%s/%s", PUNTO_MONTAJE, origen_file, origen_tag);
    sprintf(origen_meta, "%s/metadata.config", origen_path);
    sprintf(origen_logical, "%s/logical_blocks", origen_path);

    // Rutas destino
    sprintf(destino_path, "%s/files/%s/%s", PUNTO_MONTAJE, destino_file, destino_tag);

    // 1. Validar que exista el origen y esté en READY
    if (access(origen_meta, F_OK) != 0) {
        log_error(logger, "TAG: origen %s:%s no existe", origen_file, origen_tag);
        return;
    }

    t_config* meta_orig = config_create(origen_meta);
    if (!meta_orig || strcmp(config_get_string_value(meta_orig, "ESTADO"), "WORK_IN_PROGRESS") == 0) {
        log_error(logger, "TAG: origen %s:%s no está en estado COMMITED", origen_file, origen_tag);
        if (meta_orig) config_destroy(meta_orig);
        return;
    }

    // 2. Crear carpetas destino
    char cmd[1024];
    sprintf(cmd, "mkdir -p \"%s/logical_blocks\"", destino_path);
    if (system(cmd) != 0) {
        log_error(logger, "TAG: error creando directorios para %s:%s", destino_file, destino_tag);
        config_destroy(meta_orig);
        return;
    }

    // 3. Copiar metadata.config (con ESTADO=WORK_IN_PROGRESS)
    sprintf(destino_meta, "%s/metadata.config", destino_path);
    if (!config_save_in_file(meta_orig, destino_meta)) {
        log_error(logger, "TAG: error copiando metadata a %s", destino_meta);
        config_destroy(meta_orig);
        return;
    }

    // 4. Copiar todos los hardlinks lógicos (000000.dat, 000001.dat, etc.)
    DIR* dir = opendir(origen_logical);
    if (!dir) {
        log_error(logger, "TAG: no se pudo abrir logical_blocks del origen");
        config_destroy(meta_orig);
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        char src_link[512];
        char dst_link[512];
        sprintf(src_link, "%s/%s", origen_logical, entry->d_name);
        sprintf(dst_link, "%s/logical_blocks/%s", destino_path, entry->d_name);

        if (link(src_link, dst_link) != 0) {
            log_error(logger, "TAG: error creando hardlink %s → %s: %s", src_link, dst_link, strerror(errno));
            // seguir con los demás
        } else {
            log_info(logger, "TAG: hardlink copiado %s → %s:%s", entry->d_name, destino_file, destino_tag);
        }
    }
    closedir(dir);
    config_destroy(meta_orig);

    log_info(logger, "TAG → %s:%s creado exitosamente a partir de %s:%s", 
             destino_file, destino_tag, origen_file, origen_tag);
}


void commit_file_tag(const char* file, const char* tag) {

    char metadata_path[512];
    sprintf(metadata_path, "%s/files/%s/%s/metadata.config", PUNTO_MONTAJE, file, tag);

    t_config* meta = config_create(metadata_path);
    if (!meta) {
        log_error(logger, "COMMIT: no se pudo abrir metadata %s", metadata_path);
        return;
    }

    char* estado = config_get_string_value(meta, "ESTADO");
    if (estado && strcmp(estado, "COMMITED") == 0) {
        log_info(logger, "COMMIT: %s:%s ya estaba en estado COMMITED, no se realiza ninguna accion", file, tag);
        config_destroy(meta);
        return;
    }

    char** bloques_array = config_get_array_value(meta, "BLOCKS");
    t_list* bloques = list_create();

    if (bloques_array != NULL) {
        for (int i = 0; bloques_array[i] != NULL; i++) {
            list_add(bloques, strdup(bloques_array[i]));
            free(bloques_array[i]);
        }
        free(bloques_array);
    }

    int cant_bloques = list_size(bloques);
    log_info(logger, "COMMIT: %s:%s tiene %d bloques logicos", file, tag, cant_bloques);

    // aca procesamos cada bloque logico
    for (int i = 0; i < cant_bloques; i++) {

        char* str_bloque = list_get(bloques, i);
        int bloque_fisico_actual = atoi(str_bloque);

        // Calcular hash del bloque físico actual
        char* md5 = calcular_hash_bloque_fisico(bloque_fisico_actual);
        if (!md5) {
            log_error(logger, "COMMIT: no se pudo calcular hash del bloque fisico %d (%s:%s - logico %d)", bloque_fisico_actual, file, tag, i);
            continue;
        }

        int bloque_existente = buscar_bloque_por_hash(md5);

        if (bloque_existente >= 0 && bloque_existente != bloque_fisico_actual) {
            // Ya existe otro bloque fisico con el MISMO contenido -> deduplicamos, reapuntamos y liberamos el actual si queda sin refs

            char logical_path[512];
            sprintf(logical_path, "%s/files/%s/%s/logical_blocks/%06d.dat", PUNTO_MONTAJE, file, tag, i);

            // Deslinkeamos el logico del bloque fisico viejo
            unlink(logical_path);

            char nuevo_physical_path[512];
            sprintf(nuevo_physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, bloque_existente);

            if (link(nuevo_physical_path, logical_path) < 0) {
                perror("COMMIT: link al bloque fisico existente");
            }

            // Actualizar lista de BLOCKS
            char nuevo_str[16];
            sprintf(nuevo_str, "%d", bloque_existente);
            char* viejo = list_replace(bloques, i, strdup(nuevo_str));
            free(viejo);

            // Ver si el bloque fisico viejo quedo sin referencias
            char viejo_physical_path[512];
            sprintf(viejo_physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, bloque_fisico_actual);

            struct stat st;
            if (stat(viejo_physical_path, &st) == 0) {
                // 1 link = solo el archivo fisico -> ningun logico lo usa
                if (st.st_nlink == 1) {
                    bitarray_clean_bit(bitmap, bloque_fisico_actual);
                    log_info(logger, "COMMIT: bloque fisico %d liberado (deduplicado)", bloque_fisico_actual);
                }
            }

            log_info(logger, "COMMIT: %s:%s bloque logico %d deduplicado -> fisico %d (antes %d)", file, tag, i, bloque_existente, bloque_fisico_actual);
        } else {
            // No hay otro bloque con el mismo hash (o el mismo es el primero):
            // Registramos hash -> bloque_fisico_actual en el índice
            registrar_hash_bloque(md5, bloque_fisico_actual);
            log_info(logger, "COMMIT: %s:%s bloque logico %d registrado en hash index (fisico %d)", file, tag, i, bloque_fisico_actual);
        }

        free(md5);
    }

    config_set_value(meta, "ESTADO", "COMMITED");

    char* blocks_str = generar_string_lista(bloques);
    config_set_value(meta, "BLOCKS", blocks_str);
    config_save(meta);

    free(blocks_str);
    list_destroy_and_destroy_elements(bloques, free);
    config_destroy(meta);

    log_info(logger, "COMMIT: %s:%s marcado como COMMITED", file, tag);
}

void tag_file(const char* file_origen, const char* tag_origen, const char* file_destino, const char* tag_destino){
    char path_tag_origen[512];
    char path_tag_destino[512];

    // 1) Construir paths de origen y destino
    sprintf(path_tag_origen,  "%s/files/%s/%s", PUNTO_MONTAJE, file_origen,  tag_origen);
    sprintf(path_tag_destino, "%s/files/%s/%s", PUNTO_MONTAJE, file_destino, tag_destino);

    // Verificar que exista el tag origen
    struct stat st_origen;
    if (stat(path_tag_origen, &st_origen) < 0 || !S_ISDIR(st_origen.st_mode)) {
        log_error(logger, "TAG: Tag origen %s:%s no existe (%s)", file_origen, tag_origen, path_tag_origen);
        return;
    }

    // 2) Crear carpeta del file destino si no existe
    char path_file_dest[512];
    sprintf(path_file_dest, "%s/files/%s", PUNTO_MONTAJE, file_destino);
    if (mkdir(path_file_dest, 0777) < 0 && errno != EEXIST) {
        perror("TAG: mkdir file_destino");
        return;
    }

    // 3) Crear carpeta del tag destino
    if (mkdir(path_tag_destino, 0777) < 0 && errno != EEXIST) {
        perror("TAG: mkdir tag_destino");
        return;
    }

    // 4) Leer metadata del tag origen
    char meta_origen_path[512];
    sprintf(meta_origen_path, "%s/metadata.config", path_tag_origen);

    t_config* meta_origen = config_create(meta_origen_path);
    if (!meta_origen) {
        log_error(logger, "TAG: no se pudo abrir metadata origen %s", meta_origen_path);
        return;
    }

    // Levantamos TAMANIO y BLOCKS del origen
    int tamanio = config_get_int_value(meta_origen, "TAMANIO");

    char** bloques_array = config_get_array_value(meta_origen, "BLOCKS");
    t_list* bloques = list_create();

    if (bloques_array != NULL) {
        for (int i = 0; bloques_array[i] != NULL; i++) {
            list_add(bloques, strdup(bloques_array[i]));
            free(bloques_array[i]);
        }
        free(bloques_array);
    }

    int cant_bloques = list_size(bloques);

    // 5) Crear metadata del tag destino
    char meta_destino_path[512];
    sprintf(meta_destino_path, "%s/metadata.config", path_tag_destino);

    // Creamos archivo vacío para que config_create no falle
    FILE* f_meta = fopen(meta_destino_path, "w");
    if (!f_meta) {
        perror("TAG: fopen metadata destino");
        list_destroy_and_destroy_elements(bloques, free);
        config_destroy(meta_origen);
        return;
    }
    fclose(f_meta);

    t_config* meta_destino = config_create(meta_destino_path);
    if (!meta_destino) {
        log_error(logger, "TAG: no se pudo crear metadata destino %s", meta_destino_path);
        list_destroy_and_destroy_elements(bloques, free);
        config_destroy(meta_origen);
        return;
    }

    // Setear TAMANIO
    char tamanio_str[32];
    sprintf(tamanio_str, "%d", tamanio);
    config_set_value(meta_destino, "TAMANIO", tamanio_str);

    // Setear BLOCKS igual que en origen
    char* blocks_str = generar_string_lista(bloques);
    config_set_value(meta_destino, "BLOCKS", blocks_str);

    // Setear ESTADO = WORK_IN_PROGRESS (por enunciado)
    config_set_value(meta_destino, "ESTADO", "WORK_IN_PROGRESS");

    config_save(meta_destino);

    free(blocks_str);

    // 6) Crear logical_blocks del destino como hardlinks a physical_blocks
    char logical_dir_dest[512];
    sprintf(logical_dir_dest, "%s/logical_blocks", path_tag_destino);
    if (mkdir(logical_dir_dest, 0777) < 0 && errno != EEXIST) {
        perror("TAG: mkdir logical_blocks destino");
    }

    for (int i = 0; i < cant_bloques; i++) {
        char* str_bloque = list_get(bloques, i);
        int nro_fisico   = atoi(str_bloque);

        char physical_path[512];
        sprintf(physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, nro_fisico);

        char logical_path_dest[512];
        sprintf(logical_path_dest, "%s/%06d.dat", logical_dir_dest, i);

        // Creamos hardlink al mismo bloque físico
        if (link(physical_path, logical_path_dest) < 0) {
            // Si ya existe, lo podemos relinkear
            if (errno == EEXIST) {
                unlink(logical_path_dest);
                if (link(physical_path, logical_path_dest) < 0) {
                    perror("TAG: link logical_blocks destino");
                }
            } else {
                perror("TAG: link logical_blocks destino");
            }
        } else {
            log_info(logger, "TAG: %s:%s bloque logico %d apunta al fisico %d (destino %s:%s)", file_origen, tag_origen, i, nro_fisico, file_destino, tag_destino);
        }
    }

    log_info(logger, "TAG: creado %s:%s a partir de %s:%s", file_destino, tag_destino, file_origen, tag_origen);

    list_destroy_and_destroy_elements(bloques, free);
    config_destroy(meta_origen);
    config_destroy(meta_destino);
}


void delete_file_tag(const char* file, const char* tag) {
    char tag_path[512];
    char metadata_path[512];
    char logical_dir[512];

    sprintf(tag_path,      "%s/files/%s/%s", PUNTO_MONTAJE, file, tag);
    sprintf(metadata_path, "%s/metadata.config", tag_path);
    sprintf(logical_dir,   "%s/logical_blocks", tag_path);

    if (access(metadata_path, F_OK) != 0) {
        log_error(logger, "DELETE: metadata de %s:%s no existe (%s)", file, tag, metadata_path);
        return;
    }

    t_config* meta = config_create(metadata_path);
    if (!meta) {
        log_error(logger, "DELETE: no se pudo abrir metadata %s", metadata_path);
        return;
    }

    char** bloques_array = config_get_array_value(meta, "BLOCKS");
    t_list* bloques = list_create();

    if (bloques_array != NULL) {
        for (int i = 0; bloques_array[i] != NULL; i++) {
            list_add(bloques, strdup(bloques_array[i]));
            free(bloques_array[i]);
        }
        free(bloques_array);
    }

    int cant_bloques = list_size(bloques);
    log_info(logger, "DELETE: %s:%s tiene %d bloques logicos", file, tag, cant_bloques);

    for (int i = 0; i < cant_bloques; i++) {
        char* str_bloque = list_get(bloques, i);
        int nro_fisico   = atoi(str_bloque);


        char logical_path[512];
        sprintf(logical_path, "%s/%06d.dat", logical_dir, i);

        if (unlink(logical_path) == 0) {
            log_info(logger, "DELETE: hardlink eliminado %s (bloque logico %d -> fisico %d)", logical_path, i, nro_fisico);
        } else {
            log_warning(logger, "DELETE: no se pudo eliminar %s (puede no existir): %s", logical_path, strerror(errno));
        }

        // Bloque fisico 0 nunca se libera (es cero compartido)
        if (nro_fisico == 0)
            continue;

        // Ver si el bloque fisico quedo sin referencias
        char physical_path[512];
        sprintf(physical_path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, nro_fisico);

        struct stat st;
        if (stat(physical_path, &st) == 0) {
            // si tiene 1 link ningun logico lo referencia (solo el fisico)
            if (st.st_nlink == 1) {
                bitarray_clean_bit(bitmap, nro_fisico);
                log_info(logger, "DELETE: bloque fisico %d liberado (ya no tiene referencias)", nro_fisico);
            }
        } else {
             
            log_warning(logger, "DELETE: stat fallo para %s (fisico %d): %s", physical_path, nro_fisico, strerror(errno));
        }
    }

    guardar_bitmap(PUNTO_MONTAJE, logger);
    log_info(logger, "DELETE: bitmap persistido en disco");

    list_destroy_and_destroy_elements(bloques, free);
    config_destroy(meta);

    if (unlink(metadata_path) == 0) {
        log_info(logger, "DELETE: metadata %s eliminada", metadata_path);
    } else {
        log_warning(logger, "DELETE: no se pudo eliminar metadata %s: %s", metadata_path, strerror(errno));
    }

    if (rmdir(logical_dir) == 0) {
        log_info(logger, "DELETE: directorio %s eliminado", logical_dir);
    } else {
        log_warning(logger, "DELETE: no se pudo eliminar %s: %s", logical_dir, strerror(errno));
    }

    if (rmdir(tag_path) == 0) {
        log_info(logger, "DELETE: directorio de Tag %s:%s eliminado (%s)", file, tag, tag_path);
    } else {
        log_warning(logger, "DELETE: no se pudo eliminar directorio %s: %s", tag_path, strerror(errno));
    }

}

void verificacion_file_tag (char * file , char *tag){
    char path[512];
    sprintf(path, "%s/%s/%s",PUNTO_MONTAJE , file, tag);
}