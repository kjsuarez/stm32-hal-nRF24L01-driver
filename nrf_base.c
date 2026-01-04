#include "nrf_base.h"

uint8_t NrfStatusBuffer[1];
uint8_t NrfConfigBuffer[1];
uint8_t NrfTxDataBuffer[1];
uint8_t NrfCommandBuffer[1];
uint8_t NrfRxDataBuffer[1];

NrfState nrfStateObj;

int spiInterruptSafe(){
	return HAL_GPIO_ReadPin(nrf_configuration.csn_port, nrf_configuration.csn_pin) == GPIO_PIN_SET;
}
