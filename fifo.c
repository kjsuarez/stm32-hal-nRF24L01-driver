#include "fifo.h"

char uartToRadioBuffer[FIFO_BUFFER_LENGTH] = {0};
char radioToUartBuffer[FIFO_BUFFER_LENGTH] = {0};

Fifo initFifo(char (*fifoBuffer)[FIFO_BUFFER_LENGTH]){
    Fifo empty_fifo;
    empty_fifo.first = 0;
    empty_fifo.last = 0;
    empty_fifo.first_possible_addr = fifoBuffer[0];
    empty_fifo.last_possible_addr = fifoBuffer[FIFO_BUFFER_LENGTH - 1];
    return empty_fifo;
}

void fifoPush(Fifo *fifo, char data){
    // buffer empty
    if(fifo->first == 0){
        fifo->first = fifo->first_possible_addr;
        fifo->last = fifo->first_possible_addr;

        *fifo->first = data;
    } else {
        char *next_addr;
        if (fifo->last == fifo->last_possible_addr){
            next_addr = fifo->first_possible_addr;
        } else {
            next_addr = fifo->last+1;
        }
        // there's room in the buffer
        if (*next_addr == 0){
            *next_addr = data;
            fifo->last = next_addr;
        }
    }
}

char fifoPop(Fifo *fifo){
    //buffer not empty
    if(fifo->first != 0){
        char output = *fifo->first;
        *fifo->first = 0;

        if(fifo->first == fifo->last){
            *fifo->first = 0;
            fifo->first = 0;
        } else {
            char *next_addr;
            if (fifo->first == fifo->last_possible_addr){
                next_addr = fifo->first_possible_addr;
            } else {
                next_addr = fifo->first+1;
            }

            fifo->first = next_addr;
        }
        return output;
    }
    return 0;
}

