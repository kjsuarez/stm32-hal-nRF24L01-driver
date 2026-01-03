/*
 * nrf_control.h
 *
 *  Created on: Sep 11, 2025
 *      Author: kjsuarez
 */

 #ifndef SRC_NRF_CONTROL_H_
 #define SRC_NRF_CONTROL_H_
 
 #include "fifo.h"
 #define COMMAND_W_REG 0x20
 #define COMMAND_R_REG 0x00
 #define REG_AUTO_ACK 0x01
 #define COMMAND_W_TX_PAYLOAD 0xA0
 #define COMMAND_R_RX_PAYLOAD 0x61
 #define COMMAND_FLUSH_TX 0xE1
 #define COMMAND_FLUSH_RX 0xE2
 #define REG_CONFIG 0x00
 #define REG_STATUS 0x07
 #define REG_OBSERVE_TX 0x08
 #define REG_FIFO_STATUS 0x17
 #define REG_RETRANSMIT_SETUP 0x4
 #define REG_RX_PAYLOAD_SIZE 0x11
 #define CLEAR_STATUS_IRQ 0x70   //B01110000
 #define POWER_ON_RX_MODE 0x0B   //B00001011
 #define POWER_ON_TX_MODE 0x0A   //B00001010
#define POWER_OFF_TX_MODE 0x08   //B00001000
 #define NO_AUTO_RETRANSMIT 0x00
 void handleSpiIT();
 void trySpiTxData();
 void nrfSpiData();
 void transmitPacket();
 void transmitPacketNoAck();
 void handleSpiCleanUp();
 void handleAck();
 void powerUp();
 int spiIsSafe();
 void clearIrq();
 void nrfSpiCommand();
 void nrfSpiData();
 void nrfCleanUpMessage(Fifo *radioUartFifo);
 void pretransmit(Fifo *uartRadioFifo);
 void loadTransmitterPayload(Fifo *uartRadioFifo);
 void cleanUpAck(Fifo *uartRadioFifo);
 void nrfGetConfig();
 void nrfPullMessage();
 void nrfReceiverMode(Fifo *uartRadioFifo);
 void nrfStartListening();
 void nrfPowerUpBlocking();
 void nrfReceiverModeBlocking();
 void nrfReceiverSetupBlocking();
 void nrfNoOpBlocking();
 void nrfFifoStatusBlocking();
 void nrfReadConfigBlocking();
 void nrfTurnOffAckBlocking();
 void nrfTurnOffRetransmitBlocking();
 void loadTransmitterPayloadBlocking(Fifo *uartRadioFifo);
 void clearIrqBlocking();
 void nrfFlushFifoBlocking();
 void loadTransmitterPayloadBlockingWith(char dataByte);
 void nrfWriteConfigBlocking(char dataByte);
 void nrfTransmitterConfigBlocking();
 void nrfCheckStateBlocking();
 void nrfReadObserveTransmitBlocking();
 void nrfReadAutoAck();
 void nrfReadRetransmitSetupBlocking();
 void nrfResetRfChannelBlocking();
 
 void fifoToUart(Fifo *radioUartBuffer);
 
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
	 GETTING_MESSAGE, //PRIM_RX = 1
	 CLEANUP_RECEIVER, //PRIM_RX = 1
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
 
 //extern __IO ITStatus SpiInUse;
 //extern __IO ITStatus DataToSend;
 //extern __IO ITStatus CommandInProgress;
 //extern __IO ITStatus DataTxInProgress;
 //extern __IO ITStatus DataRxInProgress;
 
 extern uint8_t spiWriteBuffer[1];
 extern uint8_t spiStatusReadBuffer[1];
 extern uint8_t spiDataReadBuffer[1];
 
 extern __IO ITStatus shortWait;
 
 typedef struct nrfState {
     char status;
     char config;
     char fifoStatus;
     char autoAck;
     char observeTx;
     char setupRetransmit;
 } NrfState;

 extern NrfState nrfStateObj;


 #endif /* SRC_NRF_CONTROL_H_ */
 
