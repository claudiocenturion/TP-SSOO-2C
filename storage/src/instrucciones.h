#ifndef _INSTRUCCIONES_
#define _INSTRUCCIONES_
#include <commons/log.h>
#include <utils/cliente.h>
#include <utils/servidor.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <commons/config.h>
#include <string.h>
#include <stdio.h>
#include <commons/bitarray.h>
#include <commons/config.h>

void crear_file_tag(char* file, char* tag);
char* leer_bloque_logico(const char* file, const char* tag, int nro_bloque_logico, t_log* logger);
void modificar_tamanio(char* file, char* tag, uint32_t tamanio);
#endif