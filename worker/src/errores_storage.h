#ifndef ERRORES_STORAGE
#define ERRORES_STORAGE
#include <utils/cliente.h>
#include <utils/servidor.h>


typedef struct {
    bool ok;
    bool es_read;
    uint32_t query_id;
    t_fs_error err;
    char *data; // si es_read
} t_fs_resp;

t_fs_resp worker_recibir_rta_storage(int sock_storage, t_log *logger);
void worker_enviar_error_master(int sock_master, uint32_t query_id, t_fs_error err);
bool worker_chequear_rta_y_abort(int sock_master, t_fs_resp r, t_log *logger);
bool worker_chequear_rta_y_abort_flush(int sock_master, t_fs_resp r, t_log *logger, uint32_t query_id);


#endif