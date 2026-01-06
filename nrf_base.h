#include "main.h"
#include "nrf_configuration.h"

 extern uint8_t NrfStatusBuffer[1];
 extern uint8_t NrfConfigBuffer[1];
 extern uint8_t NrfTxDataBuffer[1];
 extern uint8_t NrfCommandBuffer[1];
 extern uint8_t NrfRxDataBuffer[1];
 extern NrfConfiguration nrf_configuration;

 extern __IO ITStatus shortWait;

 int spiInterruptSafe();

 enum NrfPrimRx {
	 OFF,
	 ON
 };
 extern enum NrfPrimRx prim_rx;

 enum NsrfState {
	 STANDBY,
	 PRELISTENING,
	 LISTENING, //PRIM_RX = 1 CE = 1
	 MESSAGE_INTERCEPTED, //PRIM_RX = 1 CE = 1
	 GETTING_MESSAGE, //PRIM_RX = 1 //PRIM_RX = 1
	 PRETRANSMIT,
	 TRANSMIT,
	 AWAIT_ACK,
	 ACK_RECEIVED,
	 POST_ACK
 };
 extern enum NsrfState nrf_state;

 enum SpiState {
	 SPI_NONE,
	 SPI_COMMAND,
	 SPI_AWAIT_COMMAND,
	 SPI_POST_COMMAND,
	 SPI_RX,
	 SPI_TX
 };
 extern enum SpiState nrf_spi_state;

 enum SpiJobState {
	 NO_JOB,
	 RX_JOB,
	 TX_JOB
 };
 extern enum SpiJobState nrf_spi_job;

 typedef struct nrfState {
	 // each of these correspond to nrf24L01 registers
     char status;          // 0x07
     char config;          // 0x00
     char fifoStatus;      // 0x17
     char autoAck;         // 0x01
     char observeTx;       // 0x08
     char setupRetransmit; // 0x04

     // buffers for communicating with SPI
     // separating blocking from IT so they can run at the same time
     uint8_t cmdBuffer[1];
     uint8_t cmdBufferIT[1];
     uint8_t statusBuffer[1];
     uint8_t statusBufferIT[1];
     uint8_t rxDataBuffer[1];
     uint8_t rxDataBufferIT[1];
     uint8_t txDataBuffer[1];
     uint8_t txDataBufferIT[1];

     // NRF interrupt state
     int spi_state;
     int task_state;
 } NrfState;

 extern NrfState nrfStateObj;

#ifndef INC_NRF_DRIVER_NRF_BASE_H_
#define INC_NRF_DRIVER_NRF_BASE_H_



#endif /* INC_NRF_DRIVER_NRF_BASE_H_ */
