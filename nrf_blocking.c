#include "main.h"
#include "nrf_control.h"
#include "fifo.h"

extern SPI_HandleTypeDef hspi2;

extern uint8_t NrfStatusBuffer[1];
extern uint8_t NrfConfigBuffer[1];
extern uint8_t NrfTxDataBuffer[1];
extern uint8_t NrfCommandBuffer[1];
extern uint8_t NrfRxDataBuffer[1];
extern uint8_t NrfFifoStatusBuffer[1];
extern uint8_t NrfConfigStatusBuffer[1];
extern uint8_t NrfObserveTransmitBuffer[1];

// spiTxBlocking() and spiRxBlocking() are the most rudimentary functions here
// they do not care about the state of the SPI which means they can step
// on the toes of spi interrupts if used directly
void spiTxBlocking(){
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	HAL_SPI_TransmitReceive(
		&hspi2,
		(uint8_t*)NrfCommandBuffer, (uint8_t*)NrfStatusBuffer,
		1, HAL_MAX_DELAY
	);
	HAL_SPI_Transmit(&hspi2, (uint8_t*)NrfTxDataBuffer, 1, HAL_MAX_DELAY);
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
	nrfStateObj.status = NrfStatusBuffer[0];
}

void spiRxBlocking(){
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	HAL_SPI_TransmitReceive(
		&hspi2,
		(uint8_t*)NrfCommandBuffer, (uint8_t*)NrfStatusBuffer,
		1, HAL_MAX_DELAY
	);
	HAL_SPI_Receive(&hspi2, (uint8_t*)NrfRxDataBuffer, 1, HAL_MAX_DELAY);
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
}


// nrfCommandBlocking and nrfReadRegisterBlocking are wrappers around
// spiTxBlocking() and spiRxBlocking() that should play nice with spi interrupts
void nrfCommandBlocking(char command, char data){
	while(!spiIsSafe()){;}
	nrf_spi_state = SPI_COMMAND;
	nrf_spi_job = TX_JOB;

	NrfCommandBuffer[0] = command;
	NrfTxDataBuffer[0] = data;
	spiTxBlocking();

	nrf_spi_state = SPI_NONE;
	nrf_spi_job = NO_JOB;
}

void nrfReadRegisterBlocking(char register_addr){
	while(!spiIsSafe()){;}
	nrf_spi_state = SPI_RX;
	nrf_spi_job = RX_JOB;

	NrfCommandBuffer[0] = COMMAND_R_REG | register_addr;
	spiRxBlocking();
	nrfStateObj.status = NrfStatusBuffer[0];

	nrf_spi_state = SPI_NONE;
	nrf_spi_job = NO_JOB;
}


// Commands
void clearIrqBlocking(){
	nrfCommandBlocking((COMMAND_W_REG | REG_STATUS), CLEAR_STATUS_IRQ);
}

void nrfTurnOffAckBlocking(){
	nrfCommandBlocking((COMMAND_W_REG | REG_AUTO_ACK), 0x0);
}

void nrfTurnOffRetransmitBlocking(){
	nrfCommandBlocking((COMMAND_W_REG | REG_RETRANSMIT_SETUP), NO_AUTO_RETRANSMIT);
}

void nrfPowerUpBlocking(){
	nrfWriteConfigBlocking(0x0A); //B00001010
	HAL_Delay(2);
}

void nrfWriteConfigBlocking(char dataByte){
	nrfCommandBlocking((COMMAND_W_REG | REG_CONFIG), dataByte);
}

void nrfFlushFifoBlocking(){
	nrf_spi_state = SPI_COMMAND;
	nrf_spi_job = TX_JOB;

	NrfCommandBuffer[0] = COMMAND_FLUSH_TX;
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
	HAL_SPI_TransmitReceive(
		&hspi2,
		(uint8_t*)NrfCommandBuffer, (uint8_t*)NrfStatusBuffer,
		1, HAL_MAX_DELAY
	);
	HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);

	NrfCommandBuffer[0] = COMMAND_FLUSH_RX;
		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
		HAL_SPI_TransmitReceive(
			&hspi2,
			(uint8_t*)NrfCommandBuffer, (uint8_t*)NrfStatusBuffer,
			1, HAL_MAX_DELAY
		);
		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
	nrf_spi_state = SPI_NONE;
	nrf_spi_job = NO_JOB;
}

void nrfReceiverConfigBlocking(){
	nrfWriteConfigBlocking(POWER_ON_RX_MODE);
	prim_rx = ON;
}

void nrfTransmitterConfigBlocking(){
	//appendix B says transmitters should set PRIM_RX and then power
	nrfWriteConfigBlocking(POWER_OFF_TX_MODE);
	nrfWriteConfigBlocking(POWER_ON_TX_MODE);
	prim_rx = OFF;
}

void nrfNoOpBlocking(){
	if(spiIsSafe() ){
		NrfCommandBuffer[0] = 0xFF;
		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_RESET);
		HAL_SPI_TransmitReceive(
			&hspi2,
			(uint8_t*)NrfCommandBuffer, (uint8_t*)NrfStatusBuffer,
			1, HAL_MAX_DELAY
		);
		HAL_GPIO_WritePin(CSN_GPIO_Port, CSN_Pin, GPIO_PIN_SET);
	}
}

void nrfFifoStatusBlocking(){
	nrfReadRegisterBlocking(REG_FIFO_STATUS);
	nrfStateObj.fifoStatus = NrfRxDataBuffer[0];
}

void transmitPacket(){
	if(nrf_state == TRANSMIT && spiIsSafe()){
		HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
		// wait at least 10µ seconds
		shortWait = SET;
		while(shortWait == SET){
			;
		}
		HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET);
		nrf_state = AWAIT_ACK;
	}
}

void transmitPacketNoAck(){
	if(nrf_state == TRANSMIT && spiIsSafe()){

		HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
		// wait at least 10µ seconds
		shortWait = SET;
		while(shortWait == SET){
			;
		}
		HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_RESET);
		nrf_state = PRETRANSMIT;

	}
}

void loadTransmitterPayloadBlocking(Fifo *uartRadioFifo){
	if(uartRadioFifo->first != 0 && nrf_state == PRETRANSMIT){
		nrfCommandBlocking(COMMAND_W_TX_PAYLOAD, fifoPop(uartRadioFifo));
	}
}

void loadTransmitterPayloadBlockingWith(char dataByte){
	nrfCommandBlocking(COMMAND_W_TX_PAYLOAD, dataByte);
}

void nrfSetPayloadSizeBlocking(){
	nrfCommandBlocking((COMMAND_W_REG | REG_RX_PAYLOAD_SIZE), 0x01);
}

void nrfReceiverSetupBlocking(){
	nrfReceiverConfigBlocking();
	nrfSetPayloadSizeBlocking();
	HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
	nrf_state = LISTENING;
	HAL_Delay(1); // should be using a shorter timer but this will do for now
}

void nrfTransmitterSetupBlocking(){
	nrfTransmitterConfigBlocking();
	nrfSetPayloadSizeBlocking();
//	HAL_GPIO_WritePin(CE_GPIO_Port, CE_Pin, GPIO_PIN_SET);
//	nrf_state = LISTENING;
//	HAL_Delay(1); // should be using a shorter timer but this will do for now
}


void nrfResetRfChannelBlocking(){
	nrfCommandBlocking((COMMAND_R_REG | 0x05), 0xA);
}

// Reading registers
void nrfReadRetransmitSetupBlocking(){
	nrfReadRegisterBlocking(REG_RETRANSMIT_SETUP);
	nrfStateObj.setupRetransmit = NrfRxDataBuffer[0];
}

void nrfCheckStateBlocking(){
	nrfReadConfigBlocking();
	nrfFifoStatusBlocking();
	nrfReadAutoAck();
	nrfReadObserveTransmitBlocking();
	nrfReadRetransmitSetupBlocking();
}

void nrfReadConfigBlocking(){
	nrfReadRegisterBlocking(REG_CONFIG);
	nrfStateObj.config = NrfRxDataBuffer[0];
}

void nrfReadObserveTransmitBlocking(){
	nrfReadRegisterBlocking(REG_OBSERVE_TX);
	nrfStateObj.observeTx = NrfRxDataBuffer[0];
}

void nrfReadAutoAck(){
	nrfReadRegisterBlocking(REG_AUTO_ACK);
	nrfStateObj.autoAck = NrfRxDataBuffer[0];
}
