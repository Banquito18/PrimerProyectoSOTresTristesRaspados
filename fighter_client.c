#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>

#include "quadffa.h"

//VARIABLES GLOBALES===================================================================================================
static volatile sig_atomic_t stop_client = 0;

//FUNCIONES============================================================================================================
//FUNCIONES PARA VALIDAR EL ID DEL COMBATIENTE=========================================================================
static int validate_id(int argc, char *argv[]){
	if(argc != 2){
		fprintf(stderr, "Uso: ./fighter_client <id %d..%d>\n", MIN_FIGHTER_ID, MAX_FIGHTER_ID);
		return -1;
	}

	char *endptr = NULL;
	errno = 0;
	long id_val = strtol(argv[1], &endptr, 10);

	if(errno != 0){
		fprintf(stderr, "Error con '%s': %s\n", argv[1], strerror(errno));
		return -1;
	}
	if(endptr == argv[1] || *endptr != '\0'){
		fprintf(stderr, "ID invalido: '%s' no es un entero valido.\n", argv[1]);
		return -1;
	}
	if(id_val < MIN_FIGHTER_ID || id_val > MAX_FIGHTER_ID){
		fprintf(stderr, "ID fuera de rango. Debe estar entre %d y %d.\n", MIN_FIGHTER_ID, MAX_FIGHTER_ID);
		return -1;
	}

	return (int)id_val;
}

//FUNCIION PARA MANEJAR CTROL + C (SIGINT)==============================================================================
static void handle_sigint(int sig){
	(void)sig;
	stop_client = -1;
}

//FUNCION PARA CONFIGURAR SIGNALS=======================================================================================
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

//FUNCION PARA CERRAR LOS PIPES=========================================================================================

static void close_fifos(int *fd_in, int *fd_out){
	if(*fd_out >= 0){
		close(*fd_out);
		*fd_out = -1;
	}
	if(*fd_in >= 0){
		close(*fd_in);
		*fd_in = -1;
	}
}

//FUNCION PARA ABRIR LOS PIPES===========================================================================================

static int open_fifos(int id, int *fd_in, int *fd_out){
	char path_in[FIFO_PATH_MAX];
	char path_out[FIFO_PATH_MAX];

	*fd_in = -1;
	*fd_out = -1;

	snprintf(path_in, sizeof(path_in), FIFO_IN, id);
	snprintf(path_out, sizeof(path_out), FIFO_OUT, id);

	printf("[CLIENTE %d] Conectando con la arena...\n", id);

	*fd_in = open(path_in, O_WRONLY);
	if(*fd_in == -1){
		if(errno == EINTR && stop_client){
			return 0;
		}
		perror("open in");
		return -1;
	}

	*fd_out = open(path_out, O_RDONLY);
	if(*fd_out == -1){
		if(errno == EINTR && stop_client){
			close_fifos(fd_in, fd_out);
			return 0;
		}
		perror("open out");
		close_fifos(fd_in, fd_out);
		return -1;
	}

	return 0;
}

//FUNCION PARA CONECTAR ESTE PROCESO CON LA ARENA=======================================================================
static int handshake(int fd_in, int fd_out, int id){
	char msg[MSG_MAX];
	char resp[MSG_MAX];
	char ok_msg[MSG_MAX];

	snprintf(msg, sizeof(msg), "%s%c", JOIN, DELIM);
	if(write(fd_in, msg, strlen(msg)) == -1){
		if(errno == EINTR && stop_client){
			return 0;
		}
		perror("write join");
		return -1;
	}

	ssize_t n = read(fd_out, resp, sizeof(resp) - 1);
	if(n > 0){
		resp[n] = '\0';
		printf("[CLIENTE %d] Respuesta del servidor: %s", id, resp);

		snprintf(ok_msg, sizeof(ok_msg), "%s%c", OK, DELIM);
		if(strcmp(resp, ok_msg) != 0){
			fprintf(stderr, "[CLIENTE %d] handshake rechazado.\n", id);
			return -1;
		}
		return 0;
	}else if(n == 0){
		printf("[CLIENTE %d] El servidor cerro la conexion.\n", id);
		return -1;
	}else{
		if(errno == EINTR && stop_client){
			return 0;
		}
		perror("read out");
		return -1;
	}
}


int main(int argc, char *argv[]){
	int id = validate_id(argc, argv);
	if(id < 0){
		return 	EXIT_FAILURE;
	}

	if(config_signal() == -1){
		return EXIT_FAILURE;
	}

	int fd_in = -1;
	int fd_out = -1;
	if(open_fifos(id, &fd_in, &fd_out) == -1){
		return EXIT_FAILURE;
	}

	if(!stop_client){
		if(handshake(fd_in, fd_out, id) == -1){
			close_fifos(&fd_in, &fd_out);
			return EXIT_FAILURE;
		}
	}

	if(stop_client){
		printf("\n[CLIENTE %d] Salida solicitada por CTRL + C.\n", id);
	}

	close_fifos(&fd_in, &fd_out);
	return EXIT_SUCCESS;
}
