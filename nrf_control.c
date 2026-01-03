/*
 * nrf_control.c
 *
 *  Created on: Sep 11, 2025
 *      Author: kjsuarez
 */

#include "main.h"
#include "nrf_control.h"
#include "fifo.h"

extern SPI_HandleTypeDef hspi2;

enum SpiState nrf_spi_state = SPI_NONE;
enum NsrfState nrf_state = STANDBY;
enum NrfPrimRx prim_rx = OFF;
enum SpiJobState nrf_spi_job = NO_JOB;

uint8_t NrfStatusBuffer[1];
uint8_t NrfConfigBuffer[1];
uint8_t NrfTxDataBuffer[1];
uint8_t NrfCommandBuffer[1];
uint8_t NrfRxDataBuffer[1];
uint8_t NrfFifoStatusBuffer[1];
uint8_t NrfConfigStatusBuffer[1];
uint8_t NrfObserveTransmitBuffer[1];

NrfState nrfStateObj;


//
//void powerUp(){
// if(SpiInUse == RESET){
//	NrfCommandBuffer[0] = COMMAND_W_REG | REG_CONFIG;
//	NrfTxDataBuffer[0] = 0x0A;
//	DataToSend = SET;
//
//	nrfSpiCommand();
// }
//}
//

void nrfReceiverMode(Fifo *uartRadioFifo){
	// When can you start receiver?
	if(spiIsSafe() && nrf_state == STANDBY && uartRadioFifo->first == 0){
		nrf_spi_state = SPI_COMMAND;
		nrf_state = PRELISTENING;
		nrf_spi_job = TX_JOB;
		NrfCommandBuffer[0] = COMMAND_W_REG | REG_CONFIG;
		NrfTxDataBuffer[0] = POWER_ON_RX_MODE; //B00001011
		nrfSpiCommand();
	}
}

void nrfStartListening(){
	if(spiIsSafe() && nrf_state == PRELISTENING){
		HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
		nrf_state = LISTENING;
	}
}

int spiIsSafe(){
	return nrf_spi_state == SPI_NONE && nrf_spi_job == NO_JOB;
}

void nrfGetConfig(){
 if(spiIsSafe()){
	NrfCommandBuffer[0] = COMMAND_R_REG | REG_CONFIG;
	NrfRxDataBuffer[0] = 0x00;

	nrf_spi_state = SPI_COMMAND;
	nrf_spi_job = RX_JOB;

	nrfSpiCommand();
 }
}

void nrfSpiCommand(){
	if(nrf_spi_state == SPI_COMMAND){
		nrf_spi_state = SPI_AWAIT_COMMAND;
		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
		HAL_SPI_TransmitReceive_IT(
			&hspi2,
			(uint8_t*)NrfCommandBuffer,
			(uint8_t*)NrfStatusBuffer,
			1
		);
	}
}

void nrfSpiData(){
	if(nrf_spi_state == SPI_POST_COMMAND && nrf_spi_job == RX_JOB){
		nrf_spi_state = SPI_RX;
		HAL_SPI_Receive_IT(&hspi2, (uint8_t*)NrfRxDataBuffer, 1);
	} else if(nrf_spi_state == SPI_POST_COMMAND && nrf_spi_job == TX_JOB){
		nrf_spi_state = SPI_TX;
		HAL_SPI_Transmit_IT(&hspi2, (uint8_t*)NrfTxDataBuffer, 1);
	}
}

// We have received message sitting on the nrf, we need to spi it onto the mcu
void nrfPullMessage(){
	if(nrf_state == MESSAGE_INTERCEPTED && spiIsSafe()){
		nrf_spi_state = SPI_COMMAND;
		nrf_spi_job = RX_JOB;
		NrfCommandBuffer[0] = COMMAND_R_RX_PAYLOAD;
		NrfRxDataBuffer[0] = 0x00;
		nrf_state = GETTING_MESSAGE;

		nrfSpiCommand();
	}
}

void nrfCleanUpMessage(Fifo *radioUartFifo){
	if(nrf_state == GETTING_MESSAGE && spiIsSafe()){
		fifoPush(radioUartFifo, NrfRxDataBuffer[0]);
		nrf_state = LISTENING;
		clearIrq();
	}
}

// We have data to send, transition into TX mode by setting CONFIG[PRIM_RX] low
void pretransmit(Fifo *uartRadioFifo){
	if(uartRadioFifo->first != 0 && spiIsSafe() && (nrf_state == STANDBY || nrf_state == LISTENING )){
		nrf_state = PRETRANSMIT;
		HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET);
		nrf_spi_job = TX_JOB;
		nrf_spi_state = SPI_COMMAND;
		NrfCommandBuffer[0] = COMMAND_W_REG | REG_CONFIG;
		NrfTxDataBuffer[0] = 0x0A; //B00001010
		prim_rx = OFF;
		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	}
}

void loadTransmitterPayload(Fifo *uartRadioFifo){
	if(uartRadioFifo->first != 0 && spiIsSafe() && nrf_state == PRETRANSMIT){
		nrf_state = TRANSMIT;

		nrf_spi_job = TX_JOB;
		nrf_spi_state = SPI_COMMAND;
		NrfCommandBuffer[0] = COMMAND_W_TX_PAYLOAD;
		NrfTxDataBuffer[0] = fifoPop(uartRadioFifo);

		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	}
}

void clearIrq(){
	if(spiIsSafe()){
		nrf_spi_state = SPI_COMMAND;
		nrf_spi_job = TX_JOB;

		NrfCommandBuffer[0] = COMMAND_W_REG | REG_STATUS;
		NrfTxDataBuffer[0] = CLEAR_STATUS_IRQ; //B01110000

		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	}
}

void handleAck(){
	if(nrf_state == ACK_RECEIVED && spiIsSafe()){

		nrf_state = POST_ACK;
		clearIrq();
	}
}

void cleanUpAck(Fifo *uartRadioFifo){
	if(nrf_state == POST_ACK && spiIsSafe()){
		if(uartRadioFifo->first != 0){
			nrf_state = PRETRANSMIT;
			loadTransmitterPayload(uartRadioFifo);
		} else {
			nrf_state = STANDBY;
		}
	}
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi2){
//	SpiDataRxReady = SET;
//	CommandInProgress = RESET;
	nrf_spi_state = SPI_POST_COMMAND;
}
void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi2){
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
	nrf_spi_state = SPI_NONE;
	nrf_spi_job = NO_JOB;
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi2){
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
	nrf_spi_state = SPI_NONE;
	nrf_spi_job = NO_JOB;

}
