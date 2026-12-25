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

//VARIABLES GLOBALES=============================================================================================

static volatile sig_atomic_t stop_server = 0;
int round_time = 15;


//FUNCIONES========================================================================================================================

//FUNCION PARA VERIFICAR LAS ENTRADAS====================================================================================
static int input_verification(int argc, char *argv[]){
//SOLO ACEPTAMOS EL FORMATO DE ENTRADAS DEL EJEMPLO DEL PDF Y LLAMADA SIN PARAMETROS (./arena_server) EL RESTO TA' MALO===
	if(argc != 1 && argc != 3){
		fprintf(stderr, "Formato de entrada invalido. FORMATOS VALIDOS:\n./arena_server --timeout <tiempo por ronda en segundos>\n./arena_server\n");
		return -1;
	}
	if(argc == 1){return 15;} //SI SOLO SE LLAMO ./arena_server SE RETORNA EL TIEMPO POR DEFFECTO ES 15 SEGUNDOS

//EN CASO DE QUE HAYA UN FORMATO DE ENTRADA VALIDO, VERIFICAR QUE LAS ENTRADAS TAMBIEN SEAN VALIDAS======================
//EL PRIMER PARAMETRO DEBE SER --timeoout
	if(strcmp(argv[1], "--timeout") != 0){
		fprintf(stderr, "La primera entrada es estrictamente --timeout\n");
		return -1;
	}

	char *endptr = NULL;
	errno = 0;
	long segundos = strtol(argv[2], &endptr, 10);

//SI ERRNO != 0 HUBO UN ERROR CON EL NUMERO
	if(errno != 0){
		fprintf(stderr, "Error con '%s': %s\n", argv[2], strerror(errno));
		return -1;
	}
//PARA CUANDO COLOQUEN SIMBOLOS QUE NO SEAN NUMERO O VACIO
	if(*endptr != '\0' || endptr == argv[2]){
		fprintf(stderr, "Valor de tiempo invalido\n");
		return -1;
	}
//SOLO TIEMPO POSITIVO (OBVIO) Y TIEMPO MAX DE 3 MINUTOS (VARIABLE)
	if(segundos <= 0){
		fprintf(stderr, "TIEMPO NEGATIVO O SIN TIEMPO?\n");
		return -1;
	}
	if(segundos > 180){
		fprintf(stderr, "Esto no es ajedrez, maximo 3 minutos por ronda\n");
		return -1;
	}
	return (int)segundos;//SI LOS PARAMETROS ESTAN BIEN, RETURNA EL TIEMPO
}

//FUNCION PARA MANEJAR CTRL+C(SIGINT)=================================================================

static void handle_sigint(int sig){
	(void)sig;
	stop_server = 1;
}

//

static int config_signal(void){
	struct sigaction sa;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = handle_sigint;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;

	if(sigaction(SIGINT, &sa, NULL) == -1){
		perror("sigaction SIGINT");
		return -1;
	}

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_IGN;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;

	if(sigaction(SIGPIPE, &sa, NULL) == -1){
		perror("sigaction SIGPIPE");
		return -1;
	}

	return 0;
}

//FUNCION PARA LIMPIAR/ELIMINAR LAS PIPES=======================================================================================

static void clean_fifos(void){
	char path[FIFO_PATH_MAX];

	for (int id = MIN_FIGHTER_ID; id <= MAX_FIGHTER_ID; id++){
		snprintf(path, sizeof(path), FIFO_IN, id);
		if (unlink(path) == -1 && errno != ENOENT){//SI HUBO PROBLEMA CON LA PIPE DE ENTRADA
			perror("unlink in");
		}

		snprintf(path, sizeof(path), FIFO_OUT, id);
		if(unlink(path) == -1 && errno != ENOENT){//SI HUBO PROBLEMA CON LA PIPE DE SALIDA
			perror("unlink out");
		}
	}
}

//FUNCION PARA CREAR LAS PIPES===========================================================================================

static int create_fifos(void){
	char path[FIFO_PATH_MAX];

	clean_fifos();//PARA ASEGURAR QUE NO HAYA PIPES ANTIGUAS.

	for(int id = MIN_FIGHTER_ID; id<= MAX_FIGHTER_ID; id++){

		snprintf(path, sizeof(path), FIFO_IN, id);
		if(mkfifo(path, 0666) == -1){
			perror("mkfifo in");
			clean_fifos();//SI OCURRE UN FALLO, SE LIMPIAN LAS PIPES
			return -1;
		}

		snprintf(path, sizeof(path), FIFO_OUT, id);
		if(mkfifo(path, 0666) == -1){
				perror("mkfifo out");
				clean_fifos();//SI OCURRE UN FALLO SE LIMPIAN LAS PIPES
				return -1;
		}
	}

	return 0;
}

static int test_client(void){
	char path_in[FIFO_PATH_MAX];
	char path_out[FIFO_PATH_MAX];
	char buf[MSG_MAX];
	char join_msg[MSG_MAX];
	char reply[MSG_MAX];

	int id = 1;
	snprintf(path_in, sizeof(path_in), FIFO_IN, id);
	snprintf(path_out, sizeof(path_out), FIFO_OUT, id);

	printf("[SERVER] Esperando al combatiente %d...\n", id);

	int fd_in = open(path_in, O_RDONLY);
	if (fd_in == -1){
		if(errno == EINTR && stop_server){
			return 0;// NO HUBO ERROR SINO QEU FUE UN CTRL+C
		}
		perror("open in");
		return -1;
	}

	int fd_out = open(path_out, O_WRONLY);
	if(fd_out == -1){
		if(errno == EINTR && stop_server){
			close(fd_in);
			return 0;
		}
		perror("open out");//Antes de hacer el close para que no se cambie el valor de errno
		close(fd_in);
		return -1;

	}

	ssize_t n = read(fd_in, buf, sizeof(buf) - 1);

	if(n > 0){
		buf[n] = '\0';
		printf("[SERVER] Recibido de ID %d: %s", id, buf);
		snprintf(join_msg, sizeof(join_msg), "%s%c", JOIN, DELIM);

		if(strcmp(buf, join_msg) == 0){
			snprintf(reply, sizeof(reply), "%s%c", OK, DELIM);

		}else{
			snprintf(reply, sizeof(reply), "%s%c", ERROR, DELIM);
		}

		if(write(fd_out, reply, strlen(reply)) == -1){
			perror("write in");
		}

	}else if(n == 0){
			printf("[SERVER] ID %d cerro el canal sin enviar datos\n", id);
	}else if(!(errno == EINTR && stop_server)){
		perror("read in");
	}

	close(fd_out);
	close(fd_in);

	return 0;
}

int main (int argc, char *argv[]){
	round_time = input_verification(argc, argv);
	if(round_time < 0) {return EXIT_FAILURE;}

	printf("[SERVER] Timeout de ronda: %d s.\n", round_time);

	if(config_signal() == -1){
		return EXIT_FAILURE;
	}

	if(create_fifos() == -1){
		return EXIT_FAILURE;
	}

	if(test_client() == -1){
		clean_fifos();
		return EXIT_FAILURE;
	}

	if(!stop_server){
		printf("[SERVER] Handshake listo. Pulsa CTRL + C para salir...\n");
	}

	while(!stop_server){
		pause();
	}

	printf("\n[SERVER] Saliendo del torneo...\n[SERVER] Limpiando tuberias...\n");
	clean_fifos();

	return EXIT_SUCCESS;
}
