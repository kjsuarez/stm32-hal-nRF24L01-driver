/*
 * nrf_control.c
 *
 *  Created on: Sep 11, 2025
 *      Author: kjsuarez
 */

#include <nrf-driver/nrf_IT.h>
#include "main.h"
#include "nrf_base.h"
#include "fifo.h"

extern SPI_HandleTypeDef hspi2;

__IO ITStatus shortWait = RESET;

enum NrfPrimRx prim_rx = OFF;
enum SpiJobState nrf_spi_job = NO_JOB;

uint8_t NrfFifoStatusBuffer[1];
uint8_t NrfConfigStatusBuffer[1];
uint8_t NrfObserveTransmitBuffer[1];

void nrfReceiverMode(Fifo *uartRadioFifo){
	// When can you start receiver?
	if(spiIsSafe() && nrfStateObj.task_state == STANDBY && uartRadioFifo->first == 0){
		nrfStateObj.spi_state = SPI_COMMAND;
		nrfStateObj.task_state = PRELISTENING;
		nrf_spi_job = TX_JOB;
		nrfStateObj.cmdBufferIT[0] = COMMAND_W_REG | REG_CONFIG;
		nrfStateObj.txDataBufferIT[0] = POWER_ON_RX_MODE; //B00001011
		nrfSpiCommand();
	}
}

void nrfStartListening(){
	if(spiIsSafe() && nrfStateObj.task_state == PRELISTENING){
		HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
		nrfStateObj.task_state = LISTENING;
	}
}

int spiIsSafe(){
	return nrfStateObj.spi_state == SPI_NONE && nrf_spi_job == NO_JOB;
}

void nrfGetConfig(){
 if(spiIsSafe()){
	nrfStateObj.cmdBufferIT[0] = COMMAND_R_REG | REG_CONFIG;
	nrfStateObj.rxDataBufferIT[0] = 0x00;
	nrfStateObj.spi_state = SPI_COMMAND;
	nrf_spi_job = RX_JOB;

	nrfSpiCommand();
 }
}

void nrfSpiCommand(){
	if(nrfStateObj.spi_state == SPI_COMMAND){
		nrfStateObj.spi_state = SPI_AWAIT_COMMAND;
		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
		HAL_SPI_TransmitReceive_IT(
			&hspi2,
			(uint8_t*)nrfStateObj.cmdBufferIT,
			(uint8_t*)nrfStateObj.statusBufferIT,
			1
		);
	}
}

void nrfSpiData(){
	if(nrfStateObj.spi_state == SPI_POST_COMMAND && nrf_spi_job == RX_JOB){
		nrfStateObj.spi_state = SPI_RX;
		HAL_SPI_Receive_IT(&hspi2, (uint8_t*)nrfStateObj.rxDataBufferIT, 1);
	} else if(nrfStateObj.spi_state == SPI_POST_COMMAND && nrf_spi_job == TX_JOB){
		nrfStateObj.spi_state = SPI_TX;
		HAL_SPI_Transmit_IT(&hspi2, (uint8_t*)nrfStateObj.txDataBufferIT, 1);
	}
}

// We have received message sitting on the nrf, we need to spi it onto the mcu
void nrfPullMessage(){
	if(nrfStateObj.task_state == MESSAGE_INTERCEPTED && spiIsSafe()){
		nrfStateObj.spi_state = SPI_COMMAND;
		nrf_spi_job = RX_JOB;
		nrfStateObj.cmdBufferIT[0] = COMMAND_R_RX_PAYLOAD;
		nrfStateObj.rxDataBufferIT[0] = 0x00;
		nrfStateObj.task_state = GETTING_MESSAGE;

		nrfSpiCommand();
	}
}

void nrfCleanUpMessage(Fifo *radioUartFifo){
	if(nrfStateObj.task_state == GETTING_MESSAGE && spiIsSafe()){
		HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
		fifoPush(radioUartFifo, nrfStateObj.rxDataBufferIT[0]);
		nrfStateObj.task_state = LISTENING;
		clearIrq();
	}
}

// We have data to send, transition into TX mode by setting CONFIG[PRIM_RX] low
void pretransmit(Fifo *uartRadioFifo){
	if(uartRadioFifo->first != 0 && spiIsSafe() && (nrfStateObj.task_state == STANDBY || nrfStateObj.task_state == LISTENING )){
		nrfStateObj.task_state = PRETRANSMIT;
		HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET);
		nrf_spi_job = TX_JOB;
		nrfStateObj.spi_state = SPI_COMMAND;
		nrfStateObj.cmdBufferIT[0] = COMMAND_W_REG | REG_CONFIG;
		nrfStateObj.txDataBufferIT[0] = 0x0A; //B00001010
		prim_rx = OFF;
		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	}
}

void loadTransmitterPayload(Fifo *uartRadioFifo){
	if(uartRadioFifo->first != 0 && spiIsSafe() && nrfStateObj.task_state == PRETRANSMIT){
		nrfStateObj.task_state = TRANSMIT;

		nrf_spi_job = TX_JOB;
		nrfStateObj.spi_state = SPI_COMMAND;
		nrfStateObj.cmdBufferIT[0] = COMMAND_W_TX_PAYLOAD;
		nrfStateObj.txDataBufferIT[0] = fifoPop(uartRadioFifo);

		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	}
}

void clearIrq(){
	if(spiIsSafe()){
		nrfStateObj.spi_state = SPI_COMMAND;
		nrf_spi_job = TX_JOB;

		nrfStateObj.cmdBufferIT[0] = COMMAND_W_REG | REG_STATUS;
		nrfStateObj.txDataBufferIT[0] = CLEAR_STATUS_IRQ; //B01110000

		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	}
}

void handleAck(){
	if(nrfStateObj.task_state == ACK_RECEIVED && spiIsSafe()){
		nrfStateObj.task_state = POST_ACK;
		clearIrq();
	}
}

void cleanUpAck(Fifo *uartRadioFifo){
	if(nrfStateObj.task_state == POST_ACK && spiIsSafe()){
		if(uartRadioFifo->first != 0){
			nrfStateObj.task_state = PRETRANSMIT;
			loadTransmitterPayload(uartRadioFifo);
		} else {
			nrfStateObj.task_state = STANDBY;
		}
	}
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi2){
//	SpiDataRxReady = SET;
//	CommandInProgress = RESET;
	nrfStateObj.spi_state = SPI_POST_COMMAND;
}
void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi2){
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
	nrfStateObj.spi_state = SPI_NONE;
	nrf_spi_job = NO_JOB;
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi2){
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
	nrfStateObj.spi_state = SPI_NONE;
	nrf_spi_job = NO_JOB;

}
