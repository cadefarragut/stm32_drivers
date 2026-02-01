/*
 * stm32f446xx_spi_driver.c
 *
 *  Created on: Jan 31, 2026
 *      Author: cade_
 */

#include "stm32f446xx_spi_driver.h"


static void spi_txe_interrupt_handle(SPI_Handle_t * pSPIHandle);
static void spi_RXNE_interrupt_handle(SPI_Handle_t * pSPIHandle);
static void spi_ovr_err_interrupt_handle(SPI_Handle_t * pSPIHandle);


/***************************************************************
 * function:		- SPI_PeriClockControl
 *
 * summary:			- This function enables/disables peripheral clock for the given SPI peripheral
 *
 * parameters:		- base address of the SPI peripheral
 * 					- ENABLE or DISABLE macros
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_PeriClockControl(SPI_RegDef_t *pSPIx, uint8_t EnorDi){
	if(EnorDi == ENABLE){
		if(pSPIx == SPI1){
			SPI1_PCLK_EN();
		}
		else if(pSPIx == SPI2){
			SPI2_PCLK_EN();
		}
		else if(pSPIx == SPI3){
			SPI3_PCLK_EN();
		}
	} else {
		if(pSPIx == SPI1){
			SPI1_PCLK_DI();
		}
		else if(pSPIx == SPI2){
			SPI2_PCLK_DI();
		}
		else if(pSPIx == SPI3){
			SPI3_PCLK_DI();
		}
	}
}


/***************************************************************
 * function:		- SPI_Init
 *
 * summary:			- This function Initializes the corresponding SPI peripheral
 *
 * parameters:		- base address of the SPI peripheral
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_Init(SPI_Handle_t *pSPIHandle){

	//peripheral clock enable

	SPI_PeriClockControl(pSPIHandle->pSPIx, ENABLE);

	// first lets configure the SPI_CR1 register

	uint32_t tempreg = 0;

	// 1. configure device mode
	tempreg |= pSPIHandle->SPIConfig.SPI_DeviceMode << SPI_CR1_MSTR;

	// 2. configure bus config
	if(pSPIHandle->SPIConfig.SPI_BusConfig == SPI_BUS_CONFIG_FD){
		//bidi mode should be cleared
		tempreg &= ~( 1 << SPI_CR1_BIDI);
	} else if(pSPIHandle->SPIConfig.SPI_BusConfig == SPI_BUS_CONFIG_HD){
		//bidi mode should be set
		tempreg |= ( 1 << SPI_CR1_BIDI);
	} else if(pSPIHandle->SPIConfig.SPI_BusConfig == SPI_BUS_CONFIG_SIMPLEX_RXONLY){
		//bidi mode should be clear
		tempreg &= ~( 1 << SPI_CR1_BIDI);
		//RXonly mode should be set
		tempreg |= (1 << SPI_CR1_RXONLY);
	}

	//3. configure the spi serial clock speed (baud rate)
	tempreg |= pSPIHandle->SPIConfig.SPI_SclkSpeed << SPI_CR1_BR;

	//4. Configure the DFF
	tempreg |= pSPIHandle->SPIConfig.SPI_DFF << SPI_CR1_DFF;

	//5. configure the CPOL
	tempreg |= pSPIHandle->SPIConfig.SPI_CPOL << SPI_CR1_CPOL;

	//6. configure the CPHA
	tempreg |= pSPIHandle->SPIConfig.SPI_CPHA << SPI_CR1_CPHA;

	//7. configure SSM
	tempreg |= pSPIHandle->SPIConfig.SPI_SSM << SPI_CR1_SSM;

	pSPIHandle->pSPIx->CR1 = tempreg;
}

/***************************************************************
 * function:		- SPI_DeInit
 *
 * summary:			- This function DeInitializes the SPI peripheral
 *
 * parameters:		- base address of the SPI peripheral
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_DeInit(SPI_RegDef_t *pSPIx){
/*	if(pSPIx == SPI1){
		SPI1_REG_RESET();
	}
	else if(pSPIx == SPI2){
		SPI2_REG_RESET();
	}
	else if(pSPIx == SPI3){
		SPI3_REG_RESET();
	}*/
}

/***************************************************************
 * function:		- SPI_GetFlagStatus
 *
 * summary:			- Check flag status
 *
 * parameters:		- base address of the SPI peripheral
 * 					- Name of flag we are checking the status of
 *
 * return:			- Flag status (SET or RESET)
 *
 * Note:			- None
 *
 */
uint8_t  SPI_GetFlagStatus(SPI_RegDef_t *pSPIx, uint32_t FlagName){
	if(pSPIx->SR & FlagName){
		return FLAG_SET;
	}
	return FLAG_RESET;
}

/***************************************************************
 * function:		- SPI_SendData
 *
 * summary:			- Blocking API to send data
 *
 * parameters:		- base address of the SPI peripheral
 * 					- pointer to data
 * 					- length of data being sent
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_SendData(SPI_RegDef_t *pSPIx, uint8_t *pTxBuffer, uint32_t Len){
	while(Len > 0){
		//1. wait until TXE is set
		while(SPI_GetFlagStatus(pSPIx, SPI_TXE_FLAG) == FLAG_RESET);

		//2. Check the DFF bit in CR1
		if(pSPIx->CR1 & (1 << SPI_CR1_DFF)){
			//16 bit dff
			//1. load the data in to the DR
			pSPIx->DR = *((uint16_t*)pTxBuffer);
			Len--;
			Len--;
			(uint16_t*)pTxBuffer++;
		} else {
			//8 bit dff
			pSPIx->DR = *(pTxBuffer);
			Len--;
			pTxBuffer++;
		}

	}
}


/***************************************************************
 * function:		- SPI_ReceiveData
 *
 * summary:			- Blocking API to receive data
 *
 * parameters:		- base address of the SPI peripheral
 * 					- base address for RxBuffer
 * 					- Length of data
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_ReceiveData(SPI_RegDef_t *pSPIx, uint8_t *pRxBuffer, uint32_t Len){
	while(Len > 0){
		//1. wait until TXE is set
		while(SPI_GetFlagStatus(pSPIx, SPI_RXNE_FLAG) == FLAG_RESET);

		//2. Check the DFF bit in CR1
		if(pSPIx->CR1 & (1 << SPI_CR1_DFF)){
			//16 bit dff
			//1. load the data from DR to RX buffer address
			*((uint16_t*)pRxBuffer) = pSPIx->DR;
			Len--;
			Len--;
			(uint16_t*)pRxBuffer++;
		} else {
			//8 bit dff
			*(pRxBuffer) = pSPIx->DR;
			Len--;
			pRxBuffer++;
		}

	}
}



/***************************************************************
 * function:		- SPI_IRQInterruptConfig
 *
 * summary:			- Enable or Disable Corresponding SPI interrupt
 *
 * parameters:		- IRQ Number
 * 					- ENABLE or DISABLE macros
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_IRQInterruptConfig(uint8_t IRQNumber, uint8_t EnorDi){
	if(EnorDi == ENABLE){
		if(IRQNumber <= 31){
			// program ISER0 reg
			*NVIC_ISER0 |= (1 << IRQNumber);
		}
		else if(IRQNumber > 31 && IRQNumber < 64){
			// program ISER1 reg
			*NVIC_ISER1 |= (1 << IRQNumber % 32);
		}
		else if(IRQNumber >= 64 && IRQNumber < 96){
			// program ISER2 reg
			*NVIC_ISER2 |= (1 << IRQNumber % 64);
		}
	} else {
		if(IRQNumber <= 31){
			// program ICER0 reg
			*NVIC_ICER0 |= (1 << IRQNumber);
		}
		else if(IRQNumber > 31 && IRQNumber < 64){
			// program ICER1 reg
			*NVIC_ICER1 |= (1 << IRQNumber % 32);
		}
		else if(IRQNumber >= 64 && IRQNumber < 96){
			// program ICER2 reg
			*NVIC_ISER2 |= (1 << IRQNumber % 64);
		}
	}
}


/***************************************************************
 * function:		- SPI_IRQPriorityConfig
 *
 * summary:			- Configure corresponding IRQ priority
 *
 * parameters:		- IRQ Number
 * 					- IRQ Priority
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_IRQPriorityConfig(uint8_t IRQNumber, uint32_t IRQPriority){
	//1. lets find out the ipr register
	uint8_t iprx = IRQNumber / 4;
	uint8_t iprx_section = IRQNumber % 4;
	uint8_t shift_amount = (8 * iprx_section) + (8 - NO_PR_BITS_IMPLEMENTED);
	*(NVIC_PR_BASE_ADDR + iprx) |= IRQPriority << shift_amount;
}


/***************************************************************
 * function:		- SPI_PeripheralControl
 *
 * summary:			- This function enables/disables the corresponding SPI peripheral
 *
 * parameters:		- base address of the SPI peripheral
 * 					- ENABLE or DISABLE macros
 *
 * return:			- None
 *
 * Note:			- This needs to be done AFTER initializing SPI peripheral settings
 *
 */
void SPI_PeripheralControl(SPI_RegDef_t *pSPIx, uint8_t EnOrDi){
	if(EnOrDi == ENABLE){
		pSPIx->CR1 |= (1 << SPI_CR1_SPE);
	} else {
		pSPIx->CR1 &= ~(1 << SPI_CR1_SPE);
	}
}

/***************************************************************
 * function:		- SPI_SSIConfig
 *
 * summary:			- This function enables/disables the corresponding SSI peripheral
 *
 * parameters:		- base address of the SPI peripheral
 * 					- ENABLE or DISABLE macros
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_SSIConfig(SPI_RegDef_t *pSPIx, uint8_t EnOrDi){
	if(EnOrDi == ENABLE){
		pSPIx->CR1 |= (1 << SPI_CR1_SSI);
	} else {
		pSPIx->CR1 &= ~(1 << SPI_CR1_SSI);
	}
}

/***************************************************************
 * function:		- SPI_SendDataIT
 *
 * summary:			- SPI Interrupt to send data (non-blocking)
 *
 * parameters:		- base address of the SPI peripheral
 * 					- base address to Tx Buffer
 * 					- Length of data
 *
 * return:			- state
 *
 * Note:			- None
 *
 */

uint8_t SPI_SendDataIT(SPI_Handle_t *pSPIHandle, uint8_t *pTxBuffer, uint32_t Len){
	uint8_t state = pSPIHandle->TxState;

	if(state != SPI_BUSY_IN_TX)
	{
		//1. Save the TX buffer address and length information in some global variables
		pSPIHandle->pTxBuffer = pTxBuffer;
		pSPIHandle->TxLen = Len;
		//2. Mark the SPI state as busy in transmission so that
		// no other code can take over the same SPI peripheral until transmission is over
		pSPIHandle->TxState = SPI_BUSY_IN_TX;

		//3. Enable the TXEIE control bit to get interrupt whenever TXE flag is set in SR
		pSPIHandle->pSPIx->CR2 |= ( 1 << SPI_CR2_TXEIE );
	}
	return state;
}

/***************************************************************
 * function:		- SPI_ReceiveDataIT
 *
 * summary:			- SPI Interrupt to receive data (non-blocking)
 *
 * parameters:		- base address of the SPI peripheral
 * 					- base address to RX Buffer
 * 					- Length of data
 *
 * return:			- state
 *
 * Note:			- None
 *
 */
uint8_t SPI_ReceiveDataIT(SPI_Handle_t *pSPIHandle, uint8_t *pRxBuffer, uint32_t Len){
	uint8_t state = pSPIHandle->RxState;

	if(state != SPI_BUSY_IN_RX)
	{
		//1. Save the TX buffer address and length information in some global variables
		pSPIHandle->pRxBuffer = pRxBuffer;
		pSPIHandle->RxLen = Len;
		//2. Mark the SPI state as busy in transmission so that
		// no other code can take over the same SPI peripheral until transmission is over
		pSPIHandle->RxState = SPI_BUSY_IN_RX;

		//3. Enable the TXEIE control bit to get interrupt whenever TXE flag is set in SR
		pSPIHandle->pSPIx->CR2 |= ( 1 << SPI_CR2_RXNEIE );
	}
	return state;
}


/***************************************************************
 * function:		- SPI_IRQHandling
 *
 * summary:			- Handle different SPI interrupts
 *
 * parameters:		- base address for SPI peripheral
 *
 * return:			- None
 *
 * Note:			- None
 *
 */
void SPI_IRQHandling(SPI_Handle_t *pSPIHandle){
	uint8_t temp1, temp2;
	// first lets check for TXE
	temp1 = pSPIHandle->pSPIx->SR & (1 << SPI_SR_TXE);
	temp2 = pSPIHandle->pSPIx->CR2 & (1 << SPI_CR2_TXEIE);

	if(temp1 && temp2) {
		// handle TXE
		spi_txe_interrupt_handle(pSPIHandle);
	}

	//lets check for RXNE
	temp1 = pSPIHandle->pSPIx->SR & (1 << SPI_SR_RXNE);
	temp2 = pSPIHandle->pSPIx->CR2 & (1 << SPI_CR2_RXNEIE);

	if(temp1 && temp2) {
		// handle RXNE
		spi_RXNE_interrupt_handle(pSPIHandle);
	}

	//lets check for ovr flag
	temp1 = pSPIHandle->pSPIx->SR & (1 << SPI_SR_OVR);
	temp2 = pSPIHandle->pSPIx->CR2 & (1 << SPI_CR2_ERRIE);

	if(temp1 && temp2) {
		// handle RXNE
		spi_ovr_err_interrupt_handle(pSPIHandle);
	}

}

// some helper function implementations

static void spi_txe_interrupt_handle(SPI_Handle_t * pSPIHandle){

	if(pSPIHandle->pSPIx->CR1 & (1 << SPI_CR1_DFF)){
		//16 bit
		pSPIHandle->pSPIx->DR = *((uint16_t*)pSPIHandle->pTxBuffer);
		pSPIHandle->TxLen--;
		pSPIHandle->TxLen--;
		(uint16_t*)pSPIHandle->pTxBuffer++;
	} else {
		//8 bit
		pSPIHandle->pSPIx->DR = *((uint16_t*)pSPIHandle->pTxBuffer);
		pSPIHandle->TxLen--;
		(uint16_t*)pSPIHandle->pTxBuffer++;
	}

	if( ! pSPIHandle->TxLen) {
		//TxLen is zero, so close the SPI transmission and inform the application that
		//TX is over.
		//This prevents interrupts from setting up of TXE flag
		SPI_CloseTransmission(pSPIHandle);
		SPI_ApplicationEventCallback(pSPIHandle, SPI_EVENT_TX_CMPLT);
	}
}
static void spi_RXNE_interrupt_handle(SPI_Handle_t * pSPIHandle){
	// do rxing as per the dff
	if(pSPIHandle->pSPIx->CR1 & (1 << 11)){
		//16 bit
		*((uint16_t*)pSPIHandle->pRxBuffer) = (uint16_t) pSPIHandle->pSPIx->DR;
		pSPIHandle->RxLen--;
		pSPIHandle->RxLen--;
		pSPIHandle->pRxBuffer--;
		pSPIHandle->pRxBuffer--;
	} else {
		// 8 bit
		*((uint16_t*)pSPIHandle->pRxBuffer) = (uint8_t) pSPIHandle->pSPIx->DR;
		pSPIHandle->RxLen--;
		pSPIHandle->pRxBuffer--;
	}

	if( ! pSPIHandle->RxLen) {
		//Reception is complete
		//turn off the rxneie interrupt
		SPI_CloseReception(pSPIHandle);
		SPI_ApplicationEventCallback(pSPIHandle, SPI_EVENT_RX_CMPLT);
	}
}
static void spi_ovr_err_interrupt_handle(SPI_Handle_t * pSPIHandle){

	uint8_t temp;

	//1. clear ovr flag
	if(pSPIHandle->TxState != SPI_BUSY_IN_TX){
		temp = pSPIHandle->pSPIx->DR;
		temp = pSPIHandle->pSPIx->SR;
	}

	(void)temp;
	//2. inform the application
	SPI_ApplicationEventCallback(pSPIHandle, SPI_EVENT_OVR_ERR);
}

void SPI_ClearOVRFlag(SPI_RegDef_t *pSPIx){
	uint8_t temp;
	temp = pSPIx->DR;
	temp = pSPIx->SR;
	(void)temp;
}
void SPI_CloseTransmission(SPI_Handle_t *pSPIHandle){
	pSPIHandle->pSPIx->CR2 &= ~(1 << SPI_CR2_TXEIE);
	pSPIHandle->pTxBuffer = NULL;
	pSPIHandle->TxLen = 0;
	pSPIHandle->TxState = SPI_READY;
}
void SPI_CloseReception(SPI_Handle_t *pSPIHandle){
	pSPIHandle->pSPIx->CR2 &= ~(1 << SPI_CR2_RXNEIE);
	pSPIHandle->pRxBuffer = NULL;
	pSPIHandle->RxLen = 0;
	pSPIHandle->RxState = SPI_READY;
}

__weak void SPI_ApplicationEventCallback(SPI_Handle_t *pSPIHandle, uint8_t AppEv){

	// this is a weak implementation . the application may override this function
}

