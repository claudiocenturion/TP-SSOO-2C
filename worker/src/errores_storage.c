#include "errores_storage.h"

#define WORKER_FS_ERROR 150

t_fs_resp worker_recibir_rta_storage(int sock_storage, t_log *logger)
{
    t_fs_resp r = {0};

    int cod = recibir_operacion(sock_storage);
    t_list *vals = recibir_paquete(sock_storage);

    if (!vals) {
        r.ok = false;
        r.err = 255;
        return r;
    }

    switch (cod)
    {
    case FS_RTA_OK:
        r.ok = true;
        r.query_id = *(uint32_t *)list_get(vals, 0);
        break;

    case FS_RTA_ERROR:
        r.ok = false;
        r.query_id = *(uint32_t *)list_get(vals, 0);
        r.err = *(uint8_t *)list_get(vals, 1);
        break;

    case FS_RTA_READ_OK:
        r.ok = true;
        r.es_read = true;
        r.query_id = *(uint32_t *)list_get(vals, 0);

        char *src = list_get(vals, 1);
        r.data = strdup(src);     // Ahora seguro
        break;

    default:
        r.ok = false;
        r.err = 255;
        break;
    }

    // Liberamos SIEMPRE con free cada elemento
    list_destroy_and_destroy_elements(vals, free);
    return r;
}

void worker_enviar_error_master(int sock_master, uint32_t query_id, t_fs_error err)
{
    t_paquete *p = crear_paquete(WORKER_FS_ERROR);
    agregar_a_paquete(p, &query_id, sizeof(uint32_t));
    uint8_t e = (uint8_t)err;
    agregar_a_paquete(p, &e, sizeof(uint8_t));
    enviar_paquete(p, sock_master);
    eliminar_paquete(p);
}

bool worker_chequear_rta_y_abort(int sock_master, t_fs_resp r, t_log *logger)
{
    if (r.ok)
        return false;
    log_error(logger, "Storage devolvio error %d para query %u", r.err, r.query_id);
    worker_enviar_error_master(sock_master, r.query_id, r.err);
    return true;
}
bool worker_chequear_rta_y_abort_flush(int sock_master, t_fs_resp r, t_log *logger, uint32_t query_id)
{
    if (r.ok)
        return false;
    log_error(logger, "Storage devolvio error %d para query %u", r.err, r.query_id);
    worker_enviar_error_master(sock_master, query_id, r.err);
    return true;
}