#include "hash.h"
#include "instrucciones.h"
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <commons/log.h>
#include <errno.h>
#include <commons/crypto.h>

extern char* PUNTO_MONTAJE;
extern t_log* logger;
extern uint32_t BLOCK_SIZE;
extern int RETARDO_ACCESO_BLOQUE;
char* path_blocks_hash_index() {
    char* path = malloc(512);
    sprintf(path, "%s/blocks_hash_index.config", PUNTO_MONTAJE);
    return path;
}

t_config* abrir_blocks_hash_index(void) {
    char* path = path_blocks_hash_index();
    t_config* cfg = NULL;

    if (access(path, F_OK) != 0) {
        FILE* f = fopen(path, "w");
        if (!f) {
            perror("No se pudo crear blocks_hash_index.config");
            free(path);
            return NULL;
        }
        fclose(f);
    }

    cfg = config_create(path);
    if (!cfg) {
        log_error(logger, "No se pudo abrir %s", path);
    }

    free(path);
    return cfg;
}


void armar_clave_hash(const char* md5, char* buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "HASH_%s", md5);
}


int buscar_bloque_por_hash(const char* md5) {
    t_config* idx = abrir_blocks_hash_index();
    if (!idx) return -1;

    char key[64];
    armar_clave_hash(md5, key, sizeof(key));

    int resultado = -1;
    if (config_has_property(idx, key)) {
        char* valor = config_get_string_value(idx, key);
        resultado = atoi(valor);
    }

    config_destroy(idx);
    return resultado;
}

// registra (o actualiza) hash -> nro_bloque_fisico
void registrar_hash_bloque(const char* md5, int nro_bloque_fisico) {
    t_config* idx = abrir_blocks_hash_index();
    if (!idx) return;

    char key[64];
    armar_clave_hash(md5, key, sizeof(key));

    char valor[16];
    sprintf(valor, "%d", nro_bloque_fisico);

    config_set_value(idx, key, valor);

    if (!config_save(idx)) {
        log_error(logger, "No se pudo guardar blocks_hash_index.config");
    } else {
        log_info(logger, "HASH_INDEX: %s -> bloque fisico %d", key, nro_bloque_fisico);
    }

    config_destroy(idx);
}


char* calcular_hash_bloque_fisico(int nro_bloque) {
    char path[512];
    sprintf(path, "%s/physical_blocks/block%04d.dat", PUNTO_MONTAJE, nro_bloque);
    usleep(RETARDO_ACCESO_BLOQUE * 1000);
    FILE* f = fopen(path, "rb");
    if (!f) {
        perror("calcular_hash_bloque_fisico: fopen");
        return NULL;
    }

    void* buffer = malloc(BLOCK_SIZE);
    if (!buffer) {
        fclose(f);
        return NULL;
    }

    size_t leidos = fread(buffer, 1, BLOCK_SIZE, f);
    fclose(f);

    if (leidos != BLOCK_SIZE) {
        log_warning(logger, "Hash de bloque fisico %d: leidos %zu bytes", nro_bloque, leidos);
    }

    char* md5 = crypto_md5(buffer, BLOCK_SIZE);
    free(buffer);

    if (!md5) {
        log_error(logger, "crypto_md5 devolvio NULL para bloque %d", nro_bloque);
        return NULL;
    }

    log_info(logger, "HASH bloque fisico %d = %s", nro_bloque, md5);
    return md5; 
}
