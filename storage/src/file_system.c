#include "file_system.h"
#include <sys/stat.h>
#include <unistd.h>
#include <commons/config.h>
#include <commons/bitarray.h>
#include <commons/log.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

extern uint32_t FS_SIZE;
extern uint32_t BLOCK_SIZE;

t_bitarray* bitmap; // variable global del bitmap

// ----------------------------------------------------------------------
// 🔹 FUNCIONES AUXILIARES DE BITMAP
// ----------------------------------------------------------------------

// Devuelve el índice del primer bloque libre, o -1 si no hay
int buscar_bloque_libre(void) {
    int max_bits = bitarray_get_max_bit(bitmap);
    for (int i = 0; i < max_bits; i++) {
        if (!bitarray_test_bit(bitmap, i)) {
            return i;
        }
    }
    return -1;
}

// Marca un bloque como ocupado
void ocupar_bloque(int index) {
    bitarray_set_bit(bitmap, index);
}

// Libera un bloque
void liberar_bloque(int index) {
    bitarray_clean_bit(bitmap, index);
}

// ----------------------------------------------------------------------
// 🔹 CREAR BITMAP INICIAL (cuando FRESH_START=TRUE)
// ----------------------------------------------------------------------
void crear_bitmap(const char* punto_montaje, t_log* logger) {
    char path[512];
    sprintf(path, "%s/bitmap.bin", punto_montaje);

    int cantidad_bloques = FS_SIZE / BLOCK_SIZE;
    int bytes_bitmap = (cantidad_bloques + 7) / 8;

    char* data = calloc(bytes_bitmap, 1); // inicializado en 0 (libre)
    bitmap = bitarray_create_with_mode(data, bytes_bitmap, LSB_FIRST);

    // Por enunciado, el bloque 0 está ocupado por el initial_file:BASE
    bitarray_set_bit(bitmap, 0);

    FILE* f = fopen(path, "wb");
    if (!f) {
        log_error(logger, "No se pudo crear %s: %s", path, strerror(errno));
        free(data);
        return;
    }

    fwrite(bitmap->bitarray, 1, bytes_bitmap, f);
    fclose(f);
    log_info(logger, "Bitmap creado en %s (%d bloques → %d bytes)", path, cantidad_bloques, bytes_bitmap);
}

// ----------------------------------------------------------------------
// 🔹 GUARDAR BITMAP ACTUALIZADO
// ----------------------------------------------------------------------
void guardar_bitmap(const char* punto_montaje, t_log* logger) {
    char path[512];
    sprintf(path, "%s/bitmap.bin", punto_montaje);

    FILE* f = fopen(path, "wb");
    if (!f) {
        log_error(logger, "Error al abrir %s para escribir: %s", path, strerror(errno));
        return;
    }

    int bytes = (bitarray_get_max_bit(bitmap) + 7) / 8;
    fwrite(bitmap->bitarray, 1, bytes, f);
    fclose(f);

    log_info(logger, "Bitmap actualizado en disco (%d bytes)", bytes);
}

// ----------------------------------------------------------------------
// 🔹 CARGAR BITMAP EXISTENTE (cuando FRESH_START=FALSE)
// ----------------------------------------------------------------------
void cargar_bitmap_existente(const char* punto_montaje, t_log* logger) {
    char path[512];
    sprintf(path, "%s/bitmap.bin", punto_montaje);

    struct stat st;
    if (stat(path, &st) == -1) {
        log_error(logger, "No existe %s para cargar (%s)", path, strerror(errno));
        return;
    }

    FILE* f = fopen(path, "rb");
    if (!f) {
        log_error(logger, "Error al abrir %s: %s", path, strerror(errno));
        return;
    }

    char* data = malloc(st.st_size);
    fread(data, 1, st.st_size, f);
    fclose(f);

    bitmap = bitarray_create_with_mode(data, st.st_size, LSB_FIRST);
    log_info(logger, "Bitmap cargado correctamente desde %s (%ld bytes)", path, st.st_size);
}

// ----------------------------------------------------------------------
// 🔹 CREAR FILESYSTEM DESDE CERO (cuando FRESH_START=TRUE)
// ----------------------------------------------------------------------
void crear_filesystem(const char* punto_montaje, t_log* logger, uint32_t fs_size, uint32_t block_size) {
    char path[512];
    char buffer[block_size];
    memset(buffer, 0, block_size);

    log_info(logger, "crear_filesystem: punto_montaje=%s fs_size=%d block_size=%d", punto_montaje, fs_size, block_size);

    // Crear estructura base
    mkdir(punto_montaje, 0777);
    sprintf(path, "%s/physical_blocks", punto_montaje);
    mkdir(path, 0777);
    sprintf(path, "%s/files", punto_montaje);
    mkdir(path, 0777);

    // Crear bloques físicos
    int cantidad_bloques = fs_size / block_size;
    for (int i = 0; i < cantidad_bloques; i++) {
        sprintf(path, "%s/physical_blocks/block%04d.dat", punto_montaje, i);
        FILE* f = fopen(path, "wb");
        if (!f) {
            log_error(logger, "Error creando bloque %s: %s", path, strerror(errno));
            continue;
        }
        fwrite(buffer, 1, block_size, f);
        fclose(f);
    }
    log_info(logger, "Se crearon %d bloques físicos", cantidad_bloques);

    // Crear superblock.config
    sprintf(path, "%s/superblock.config", punto_montaje);
    FILE* super = fopen(path, "w");
    if (!super) {
        log_error(logger, "No se pudo crear superblock.config: %s", strerror(errno));
        return;
    }
    fprintf(super, "FS_SIZE=%d\n", fs_size);
    fprintf(super, "BLOCK_SIZE=%d\n", block_size);
    fclose(super);
    log_info(logger, "superblock.config creado");

    // Crear bitmap
    crear_bitmap(punto_montaje, logger);

    // Crear estructura del archivo inicial (initial_file:BASE)
    sprintf(path, "%s/files/initial_file", punto_montaje);
    mkdir(path, 0777);
    sprintf(path, "%s/files/initial_file/BASE", punto_montaje);
    mkdir(path, 0777);
    sprintf(path, "%s/files/initial_file/BASE/logical_blocks", punto_montaje);
    mkdir(path, 0777);

    // Crear metadata.config
    sprintf(path, "%s/files/initial_file/BASE/metadata.config", punto_montaje);
    FILE* meta = fopen(path, "w");
    if (!meta) {
        log_error(logger, "Error al crear metadata.config en %s: %s", path, strerror(errno));
        return;
    }
    fprintf(meta, "TAMAÑO=%d\n", block_size);
    fprintf(meta, "BLOCKS=[0]\n");
    fprintf(meta, "ESTADO=WORK_IN_PROGRESS\n");
    fclose(meta);

    // Hardlink del bloque lógico al bloque físico 0
    char logical_link[512], physical_path[512];
    sprintf(logical_link, "%s/files/initial_file/BASE/logical_blocks/000000.dat", punto_montaje);
    sprintf(physical_path, "%s/physical_blocks/block0000.dat", punto_montaje);

    log_info(logger, "Intentando hardlink: %s -> %s", logical_link, physical_path);
    if (link(physical_path, logical_link) == 0)
        log_info(logger, "Hardlink inicial creado (000000.dat → block0000.dat)");
    else
        log_error(logger, "Error creando hardlink inicial %s -> %s: %s", physical_path, logical_link, strerror(errno));

    log_info(logger, "Filesystem inicializado correctamente en %s", punto_montaje);
}

// ----------------------------------------------------------------------
// 🔹 INICIALIZAR FILESYSTEM GENERAL (se llama desde main)
// ----------------------------------------------------------------------
void inicializar_file_system(const char* punto_montaje, const char* fresh_start_flag, t_log* logger) {
    if (strcasecmp(fresh_start_flag, "TRUE") == 0) {
        log_info(logger, "FRESH_START=TRUE → formateando FileSystem");
        crear_filesystem(punto_montaje, logger, FS_SIZE, BLOCK_SIZE);
    } else {
        log_info(logger, "FRESH_START=FALSE → cargando FileSystem existente");
        cargar_bitmap_existente(punto_montaje, logger);
    }
}
