/*
 * nrf_configuartion.h
 *
 *  Created on: Dec 28, 2025
 *      Author: kjsuarez
 */

enum transmitionMode {
	RECIEVER_MODE,
	TRANSMITER_MODE,
	RECIEVER_TRANSMITER_MODE
};

enum sendAck {
	SEND_ACK,
	DONT_SEND_ACK
};

enum recieveAck {
	EXPECT_ACK,
	DONT_EXPECT_ACK
};

typedef struct nrfConfiguration {
	// The SPI interface connected to the NRF
	SPI_HandleTypeDef *spi_handle;

	// Chip Select Not GPIO pin
	GPIO_TypeDef *csn_port;
	uint16_t csn_pin;

	// Chip Enable GPIO pin
	GPIO_TypeDef *ce_port;
	uint16_t ce_pin;

	//Timer for startup and changing states
	TIM_TypeDef *settling_timer;

	int transmition_mode;
	int send_ack;
	int recieve_ack;

} NrfConfiguration;

void configureNrf(NrfConfiguration nrf_config);
void resetLostCountBlocking();
void nrfRadioUpkeep();

#ifndef INC_NRF_CONFIGUARTION_H_
#define INC_NRF_CONFIGUARTION_H_



#endif /* INC_NRF_CONFIGUARTION_H_ */
