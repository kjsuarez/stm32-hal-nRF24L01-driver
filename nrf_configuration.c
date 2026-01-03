#include <nrf-driver/nrf_IT.h>
#include "main.h"
#include "nrf_base.h"
#include "nrf_configuration.h"
#include <stdbool.h>

void configureNrf(NrfConfiguration nrf_config){
	clearIrqBlocking();
	nrfFlushFifoBlocking();
//	nrfPowerUpBlocking();
	if(nrf_config.transmition_mode == TRANSMITER_MODE){
		// appendix B says transmitters should
		// set PRIM_RX and then power
		nrfWriteConfigBlocking(POWER_OFF_TX_MODE);
		if(nrf_config.recieve_ack == DONT_EXPECT_ACK){
			nrfTurnOffRetransmitBlocking();
//			nrfTurnOffAckBlocking();
		}
		// set address width
		// set frequency channel
		// set data rate
		nrfWriteConfigBlocking(POWER_ON_TX_MODE);
		HAL_Delay(1);
	} else {
		nrfReceiverSetupBlocking();
	}

}

void resetLostCountBlocking(){
	if((nrfStateObj.observeTx & 0xf0) == 0xf0){
		nrfResetRfChannelBlocking();
	}
}

void nrfRadioUpkeep(){
	if((nrfStateObj.status & 0x10) == 0x10){
		clearIrqBlocking();
	}
}
