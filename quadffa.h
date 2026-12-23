#ifndef QUADFFA_H

#define QUADFFA_H

#define MAX_FIGHTERS 4
#define MIN_FIGHTER_ID 1
#define MAX_FIGHTER_ID 4
#define FIFO_PATH_MAX 64
#define MSG_MAX 256

#define FIFO_IN "/tmp/quadffa_in_%d" //Peleador escribe, arena lee
#define FIFO_OUT "/tmp/quadffa_out_%d" //Arena escribe, peleador lee

#define DELIM '\n'

#define JOIN "JOIN"
#define QUIT "QUIT"
#define OK "OK"
#define ERROR "ERROR"

#endif /* QUADFFA_H */
