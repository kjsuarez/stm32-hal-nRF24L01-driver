/*
 * fifo.h
 *
 *  Created on: Sep 14, 2025
 *      Author: kjsuarez
 */

#ifndef SRC_FIFO_H_
#define SRC_FIFO_H_
#define FIFO_BUFFER_LENGTH 10

typedef struct fifo {
    char *first;
    char *last;
    char *first_possible_addr;
    char *last_possible_addr;
} Fifo;
Fifo initFifo(char (*fifoBuffer)[FIFO_BUFFER_LENGTH]);
void fifoPush(Fifo *fifo, char data);
char fifoPop(Fifo *fifo);

extern char uartToRadioBuffer[FIFO_BUFFER_LENGTH];
extern char radioToUartBuffer[FIFO_BUFFER_LENGTH];

#endif /* SRC_FIFO_H_ */
