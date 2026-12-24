//CABECERA ==================================
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "quadffa.h"

int round_time = 15;

//FUNCION PARA VERIFICAR LAS ENTRADAS====================================================================================
static int input_verification(int argc, char *argv[]){
//SOLO ACEPTAMOS EL FORMATO DE ENTRADAS DEL EJEMPLO DEL PDF Y LLAMADA SIN PARAMETROS (./arena_server) EL RESTO TA' MALO===
	if(argc != 1 && argc != 3){
		fprintf(stderr, "Formato de entrada invalido. FORMATOS VALIDOS:\n./arena_server --timeout <tiempo por ronda en segundos>\n./arena_server\n");
		return -1;
	}
	if(argc == 1){return 15;}
//EN CASO DE QUE HAYA UN FORMATO DE ENTRADA VALIDO, VERIFICAR QUE LAS ENTRADAS TAMBIEN SEAN VALIDAS======================
	if(strcmp(argv[1], "--timeout") != 0){
		fprintf(stderr, "La primera entrada es estrictamente --timeout\n");
		return -1;
	}

	char *endptr = NULL;
	errno = 0;
	long segundos = strtol(argv[2], &endptr, 10);

	if(errno != 0){
		fprintf(stderr, "Error con '%s': %s\n", argv[2], strerror(errno));
		return -1;
	}
	if(*endptr != '\0' || endptr == argv[2]){
		fprintf(stderr, "Valor de tiempo invalido\n");
		return -1;
	}
	if(segundos <= 0){
		fprintf(stderr, "TIEMPO NEGATIVO O SIN TIEMPO?\n");
		return -1;
	}
	if(segundos > 180){
		fprintf(stderr, "Esto no es ajedrez, maximo 3 minutos por ronda\n");
		return -1;
	}
	return (int)segundos;
}

int main (int argc, char *argv[]){
	round_time = input_verification(argc, argv);
	if(round_time < 0) {return EXIT_FAILURE;}

	printf("[SERVER] Timeout de ronda: %d s.\n", round_time);
	return EXIT_SUCCESS;
}
