#ifndef MFRC522_H
#define MFRC522_H

#include <stdint.h>
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_def.h"


/*--REGISTROS--*/
#define VERSION_REG  		0x37
#define TX_CONTROL_REG 		0x14
#define FIFO_DATA_REG 		0x09 //Bytes recibidos o bytes a transmittir. Si escribimos varias veces en la FIFO, los bytes se desplazan (First In First Out). Caben hasta 64 bytes. Al leer, cada lectura saca de la FIFO el byte leido
#define FIFO_LEVEL_REG 		0x0a //Indica cuantos bytes hay guardados en la FIFO. El bit 7 si se pone a 1 vacía el FIFO
#define COMMAND_REG 		0x01
#define BIT_FRAMING_REG		0x0d //Bit 7 indica inicio transmision. Tres primeros bits indican bits a enviar
#define COM_IRQ_REG			0x04
#define ERROR_REG			0x06
#define CONTROL_REG			0x0c
#define TX_ASK_REG 			0x15
#define RX_MODE_REG			0x13

/*--COMANDOS--*/
#define IDLE         0x00
#define TRANSCEIVE 			0x0c // CommandReg: Transceive (0x02 corresponde a GenerateRandomID)

/*--MÁSCARAS--*/
#define ANTENNA_ENABLE 		0x03 //bits 0 y 1 de TxControlReg

HAL_StatusTypeDef MFRC522_ReadReg(SPI_HandleTypeDef *hspi, uint8_t addr, uint8_t* value);
HAL_StatusTypeDef MFRC522_WriteReg(SPI_HandleTypeDef *hspi, uint8_t addr, uint8_t data);
HAL_StatusTypeDef MFRC522_Init(SPI_HandleTypeDef *hspi);
HAL_StatusTypeDef MFRC522_AntennaOn(SPI_HandleTypeDef *hspi);
HAL_StatusTypeDef MFRC522_Transceive(SPI_HandleTypeDef *hspi, uint8_t* data, uint8_t length, uint8_t *response, uint8_t tx_last_bits, uint8_t *response_length);
HAL_StatusTypeDef MFRC522_Request(SPI_HandleTypeDef *hspi);
HAL_StatusTypeDef MFRC522_ReadUID(SPI_HandleTypeDef *hspi, uint8_t uid[10], uint8_t *uid_length);
HAL_StatusTypeDef MFRC522_DetectAndReadUID(SPI_HandleTypeDef *hspi, uint8_t uid[10], uint8_t *uid_length);

#endif
