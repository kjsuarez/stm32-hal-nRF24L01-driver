#include "main.h"

 extern uint8_t NrfStatusBuffer[1];
 extern uint8_t NrfConfigBuffer[1];
 extern uint8_t NrfTxDataBuffer[1];
 extern uint8_t NrfCommandBuffer[1];
 extern uint8_t NrfRxDataBuffer[1];

 extern __IO ITStatus shortWait;

 typedef struct nrfState {
	 // each of these correspond to nrf24L01 registers
     char status;          // 0x07
     char config;          // 0x00
     char fifoStatus;      // 0x17
     char autoAck;         // 0x01
     char observeTx;       // 0x08
     char setupRetransmit; // 0x04
 } NrfState;

 extern NrfState nrfStateObj;

#ifndef INC_NRF_DRIVER_NRF_BASE_H_
#define INC_NRF_DRIVER_NRF_BASE_H_



#endif /* INC_NRF_DRIVER_NRF_BASE_H_ */
