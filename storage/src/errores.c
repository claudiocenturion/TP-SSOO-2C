#include "instrucciones.h"
#include "file_system.h"
#include "hash.h"
#include "errores.h"
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <commons/log.h>
#include <errno.h>


void storage_enviar_ok(int sock_worker, uint32_t query_id) {
    t_paquete* p = crear_paquete(FS_RTA_OK);
    agregar_a_paquete(p, &query_id, sizeof(uint32_t));
    enviar_paquete(p, sock_worker);
    eliminar_paquete(p);
}

void storage_enviar_error(int sock_worker, uint32_t query_id, t_fs_error err) {
    printf("Enviando error a worker\n");
    t_paquete* p = crear_paquete(FS_RTA_ERROR);
    agregar_a_paquete(p, &query_id, sizeof(uint32_t));
    uint8_t e = (uint8_t)err;
    agregar_a_paquete(p, &e, sizeof(uint8_t));
    //logueame todos los parametros que envio
    //cambialo por printfs
    printf("Query ID: %d\n", query_id);
    printf("Error: %d\n", err);
    
    enviar_paquete(p, sock_worker);
    eliminar_paquete(p);
}

void storage_enviar_read_ok(int sock_worker, uint32_t query_id, const char* data) {
    t_paquete* p = crear_paquete(FS_RTA_READ_OK);
    agregar_a_paquete(p, &query_id, sizeof(uint32_t));
    agregar_a_paquete(p, (void*)data, (int)strlen(data) + 1); // incluye \0
    enviar_paquete(p, sock_worker);
    eliminar_paquete(p);
}

static bool str_blank(const char* s) {
    return s == NULL || *s == '\0';
}

static void armar_path_metadata(char* out, size_t n, const char* punto_montaje, const char* file, const char* tag) {

    snprintf(out, n, "%s/files/%s/%s/metadata.config", punto_montaje, file, tag);
}


t_fs_error validar_filetag_existe(const char* punto_montaje, const char* file, const char* tag, char* meta_out, size_t n) {
    if (str_blank(punto_montaje) || str_blank(file) || str_blank(tag) || meta_out == NULL || n == 0) {
        return FS_ERR_FILETAG_INEXISTENTE;
    }

    armar_path_metadata(meta_out, n, punto_montaje, file, tag);

    if (access(meta_out, F_OK) != 0) return FS_ERR_FILETAG_INEXISTENTE;
    return FS_ERR_NONE;
}

t_fs_error validar_filetag_no_existe(const char* punto_montaje, const char* file, const char* tag) {
    if (str_blank(punto_montaje) || str_blank(file) || str_blank(tag)) {

        return FS_ERR_FILETAG_PREEXISTE;
    }

    char meta[512];
    armar_path_metadata(meta, sizeof(meta), punto_montaje, file, tag);

    if (access(meta, F_OK) == 0) return FS_ERR_FILETAG_PREEXISTE;
    return FS_ERR_NONE;
}

t_fs_error validar_no_commited_para_escritura(t_config* meta) {
    if (!meta) return FS_ERR_ESCRITURA_NO_PERMITIDA;

    const char* estado = config_get_string_value(meta, "ESTADO");
    if (estado != NULL && strcmp(estado, "COMMITED") == 0)
        return FS_ERR_ESCRITURA_NO_PERMITIDA;

    return FS_ERR_NONE;
}

t_fs_error validar_rango_rw_bytes(t_config* meta, uint32_t offset, uint32_t size) {
    if (!meta) return FS_ERR_FUERA_DE_LIMITE;

 
    uint32_t tamanio = (uint32_t) config_get_int_value(meta, "TAMANIO");

    if (size == 0) {
        return (offset <= tamanio) ? FS_ERR_NONE : FS_ERR_FUERA_DE_LIMITE;
    }

   
    if (offset >= tamanio) return FS_ERR_FUERA_DE_LIMITE;
    if (size > tamanio) return FS_ERR_FUERA_DE_LIMITE;
    if (offset > (tamanio - size)) return FS_ERR_FUERA_DE_LIMITE;

    return FS_ERR_NONE;
}

t_fs_error validar_truncate_multiplo(uint32_t nuevo_tamanio, uint32_t block_size) {
    if (block_size == 0) return FS_ERR_FUERA_DE_LIMITE;
    if (nuevo_tamanio % block_size != 0) return FS_ERR_FUERA_DE_LIMITE;
    return FS_ERR_NONE;
}

t_fs_error validar_hay_espacio_para_bloques(uint32_t bloques_necesarios, t_bitarray* bitmap) {
    if (bloques_necesarios == 0) return FS_ERR_NONE;
    if (!bitmap || !bitmap->bitarray) return FS_ERR_ESPACIO_INSUFICIENTE;

    
    uint32_t cant_bits = (uint32_t)(bitmap->size * 8);

    uint32_t libres = 0;
    for (uint32_t i = 0; i < cant_bits; i++) {
        if (!bitarray_test_bit(bitmap, i)) {
            libres++;
            if (libres >= bloques_necesarios) return FS_ERR_NONE;
        }
    }
    return FS_ERR_ESPACIO_INSUFICIENTE;
}