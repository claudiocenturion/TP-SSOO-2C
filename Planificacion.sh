#!/bin/bash
./../configure.sh ALGORITMO_PLANIFICACION FIFO
./../configure.sh TIEMPO_AGING 500
./../configure.sh TAM_MEMORIA 1024
./../configure.sh RETARDO_MEMORIA 50
./../configure.sh RETARDO_OPERACION 25
./../configure.sh RETARDO_ACCESO_BLOQUE 25
./../configure.sh FRESH_START TRUE