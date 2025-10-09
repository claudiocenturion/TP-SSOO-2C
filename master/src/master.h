#ifndef _MASTER_
#define _MASTER_

// Variables globales de configuración (manteniendo los mismos nombres)
#include <commons/config.h>
#include <commons/log.h>

extern char* TIEMPO_AGING;
extern char* ALGORITMO_PLANIFICACION;
extern int PUERTO_ESCUCHA;
extern char* LOG_LEVEL;
extern t_log* logger;
extern t_config* config;

#endif