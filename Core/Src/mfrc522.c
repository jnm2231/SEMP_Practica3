#include "mfrc522.h"

static void MFRC522_CRC_A(const uint8_t *data, uint8_t length, uint8_t crc_result[2])
{
    uint16_t crc = 0x6363;

    for (uint8_t i = 0; i < length; i++)
    {
        crc ^= data[i];

        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0x8408;
            else
                crc >>= 1;
        }
    }

    crc_result[0] = (uint8_t)(crc & 0xFF);
    crc_result[1] = (uint8_t)(crc >> 8);
}

HAL_StatusTypeDef MFRC522_ReadReg(SPI_HandleTypeDef *hspi, uint8_t addr, uint8_t* value){
	uint8_t tx[2];
	uint8_t rx[2] = {0};

	tx[0] = ((addr << 1) & 0x7E) | 0x80; // Mismo formato SPI, con bit 7 = lectura
	tx[1] = 0x0;

	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); 	//seleccionamos el chipselect del MRFC522
	HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(hspi, tx, rx, 2, 100);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); 	//deseleccionamos el MRFC522

	if(status == HAL_OK){
		*value = rx[1];
	}

	return status;
}

HAL_StatusTypeDef MFRC522_WriteReg(SPI_HandleTypeDef *hspi, uint8_t addr, uint8_t data){
	uint8_t tx[2];

	tx[0] = (addr << 1) & 0x7E; // SPI: bit 7 = escritura, bits 6..1 = direccion, bit 0 = 0
	tx[1] = data;

	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_StatusTypeDef status = HAL_SPI_Transmit(hspi, tx, 2, 100);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

	return status;
}

HAL_StatusTypeDef MFRC522_AntennaOn(SPI_HandleTypeDef *hspi){
	uint8_t value;
	HAL_StatusTypeDef status;

	if (hspi == NULL)
			return HAL_ERROR;

	status = MFRC522_ReadReg(hspi, TX_CONTROL_REG, &value);
	if(status != HAL_OK){
		return status;
	}

	value |= 0x3;
	status = MFRC522_WriteReg(hspi, TX_CONTROL_REG, value);

	return status;
}

HAL_StatusTypeDef MFRC522_Init(SPI_HandleTypeDef *hspi){
	uint8_t version;
	uint8_t i = 0;
	HAL_StatusTypeDef status;

	if (hspi == NULL)
		return HAL_ERROR;

	HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET); //Mantenemos el PE3 en HIGH para que el giroscopio esté deseleccionado

	while(i<10){
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); //Nos aseguramos de que PA4 (CS del MFRC522) está deseleccionado antes de reiniciar
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET); //Reseteamos el MRFC522 poniendo el PA3 (RST) a 0 (activo nivel bajo), para evitar que estuviera en un estado inesperado al iniciar la comunicación
		HAL_Delay(10);
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET); //quitamos el reset
		HAL_Delay(10); //tiempo para que se estabilice

		status = MFRC522_ReadReg(hspi, VERSION_REG, &version);

		if (status == HAL_OK){
			if (version == 0x91 || version == 0x92)
				break;
		}
		i++;
	}

	if(i >= 10)
		return HAL_ERROR;

	//Configurar la modulación
	status = MFRC522_WriteReg(hspi, TX_ASK_REG, 0x40);
	if (status != HAL_OK) return status;

	status = MFRC522_WriteReg(hspi, RX_MODE_REG, 0x08); //Para descartar señales de menos de cuatro bits
	if (status != HAL_OK) return status;

	if (status != HAL_OK)
	    return status;

	return MFRC522_AntennaOn(hspi);
}

HAL_StatusTypeDef MFRC522_Transceive(SPI_HandleTypeDef *hspi, uint8_t* data, uint8_t length, uint8_t *response, uint8_t tx_last_bits, uint8_t *response_length){
	HAL_StatusTypeDef status;
	uint8_t irq = 0;
	uint8_t error = 0;
	uint8_t fifo_level = 0;
	uint32_t start_time;
	*response_length = 0;

	if (hspi == NULL || data == NULL || length == 0 || length > 64)
		return HAL_ERROR;

	//Detener comandos anteriores
	 status = MFRC522_WriteReg(hspi, COMMAND_REG, 0x00);
	 if (status != HAL_OK) return status;

	//Borrar indicadores anteriores
	status = MFRC522_WriteReg(hspi, COM_IRQ_REG, 0x7F);
	if (status != HAL_OK) return status;

	//Vaciar el FIFO
	status = MFRC522_WriteReg(hspi, FIFO_LEVEL_REG, 0x80);
	if (status != HAL_OK) return status;

	//Introducir los bytes en el FIFO
	for (uint8_t i = 0; i < length; i++)
	{
		status = MFRC522_WriteReg(hspi, FIFO_DATA_REG, data[i]);
		if (status != HAL_OK) return status;
	}

	//Configuramos cuántos bits del último byte son válidos
	status = MFRC522_WriteReg(hspi, BIT_FRAMING_REG, tx_last_bits);
	if (status != HAL_OK) return status;

	//Seleccionamos el comando Transceive
	status = MFRC522_WriteReg(hspi, COMMAND_REG, TRANSCEIVE);
	if (status != HAL_OK) return status;

	//Iniciamos la transmisión
	status = MFRC522_WriteReg(hspi, BIT_FRAMING_REG, 0x80 | tx_last_bits); // 1000 0xxx
	if (status != HAL_OK) return status;

	start_time = HAL_GetTick();

	while (1) {
		status = MFRC522_ReadReg(hspi, COM_IRQ_REG, &irq);
		if (status != HAL_OK)
			break;

		// RxIRq, IdleIRq o ErrIRq
		if (irq & 0x32)
			break;

		// TimerIRq o timeout del STM32
		if ((irq & 0x01) || (HAL_GetTick() - start_time >= 30U)) {
			status = HAL_TIMEOUT;
			break;
		}
	}

	//Comprobar errores del MFRC522
	if (status == HAL_OK) {
		status = MFRC522_ReadReg(hspi, ERROR_REG, &error);

		// Errores, incluida una posible colisión
		if (status == HAL_OK && (error & 0xDF))
			status = HAL_ERROR;
	}

	//Recuperar la respuesta
	if (status == HAL_OK) {
		status = MFRC522_ReadReg(hspi, FIFO_LEVEL_REG, &fifo_level);

		if (status == HAL_OK) {
			if (fifo_level == 0 || fifo_level > 64U) {
				status = HAL_ERROR;
			} else {
				for (uint8_t i = 0; i < fifo_level; i++) {
					status = MFRC522_ReadReg(hspi, FIFO_DATA_REG, &response[i]);

					if (status != HAL_OK)
						break;
				}
			}
		}
	}

	*response_length = fifo_level;

	//Finalizar la operación (también si hubo timeout o error)
	HAL_StatusTypeDef stop_status;

	// Desactivar StartSend
	stop_status = MFRC522_WriteReg(hspi, BIT_FRAMING_REG, tx_last_bits);

	if (status == HAL_OK)
	    status = stop_status;

	// Detener Transceive
	stop_status = MFRC522_WriteReg(hspi, COMMAND_REG, 0x00);

	if (status == HAL_OK)
	    status = stop_status;

	return status;
}

HAL_StatusTypeDef MFRC522_Request(SPI_HandleTypeDef *hspi)
{
    uint8_t REQA = 0x26;
    uint8_t ATQA[64] = {0};
    uint8_t control;
    uint8_t response_length = 0;

    // Enviar REQA (7 bits) y recibir ATQA
    HAL_StatusTypeDef status = MFRC522_Transceive(hspi, &REQA, sizeof(REQA), ATQA, 7, &response_length);

    if (status != HAL_OK)
        return status;

    // ATQA debe contener exactamente 2 bytes
    if (response_length != 2)
        return HAL_ERROR;

    // Comprobar que el último byte recibido está completo
    status = MFRC522_ReadReg(hspi, CONTROL_REG, &control);

    if (status != HAL_OK)
        return status;

    if ((control & 0x07) != 0)
        return HAL_ERROR;

    return HAL_OK;
}

HAL_StatusTypeDef MFRC522_ReadUID(SPI_HandleTypeDef *hspi, uint8_t uid[10], uint8_t *uid_length)
{
    if (hspi == NULL || uid == NULL || uid_length == NULL)
        return HAL_ERROR;

    *uid_length = 0;

    HAL_StatusTypeDef status;

    uint8_t cascade_cmd[3] = {0x93, 0x95, 0x97};
    uint8_t uid_temp[10] = {0};
    uint8_t uid_count = 0;

    // Hasta tres niveles de anticolision/seleccion
    for (uint8_t level = 0; level < 3; level++)
    {
        // -----------------------------------------
        // 1. ANTICOLISION
        // -----------------------------------------

        uint8_t anticoll_cmd[2] = {cascade_cmd[level], 0x20};
        uint8_t response[64] = {0};
        uint8_t response_length = 0;

        status = MFRC522_Transceive(
            hspi,
            anticoll_cmd,
            2,
            response,
            0,
            &response_length
        );

        if (status != HAL_OK)
            return status;

        // Esperamos 4 bytes de identificacion + BCC
        if (response_length != 5)
            return HAL_ERROR;

        // Comprobar que la respuesta contiene bytes completos
        uint8_t control = 0;

        status = MFRC522_ReadReg(hspi, CONTROL_REG, &control);

        if (status != HAL_OK)
            return status;

        if ((control & 0x07) != 0)
            return HAL_ERROR;

        // -----------------------------------------
        // 2. COMPROBAR BCC
        // -----------------------------------------

        uint8_t bcc = response[0] ^ response[1] ^
                      response[2] ^ response[3];

        if (bcc != response[4])
            return HAL_ERROR;

        // -----------------------------------------
        // 3. GUARDAR BYTES DEL UID
        // -----------------------------------------

        // 0x88 es Cascade Tag, NO forma parte del UID
        uint8_t has_ct = (response[0] == 0x88);

        if (has_ct && level == 2)
            return HAL_ERROR;

        uint8_t start = has_ct ? 1 : 0;
        uint8_t count = has_ct ? 3 : 4;

        if (uid_count + count > 10)
            return HAL_ERROR;

        for (uint8_t i = 0; i < count; i++)
        {
            uid_temp[uid_count++] = response[start + i];
        }

        // -----------------------------------------
        // 4. CONSTRUIR SELECT
        // -----------------------------------------

        uint8_t select_cmd[9] = {0};

        select_cmd[0] = cascade_cmd[level];
        select_cmd[1] = 0x70;

        // Copiamos identificacion + BCC
        for (uint8_t i = 0; i < 5; i++)
        {
            select_cmd[i + 2] = response[i];
        }

        // CRC_A calculado sobre los 7 primeros bytes
        MFRC522_CRC_A(select_cmd, 7, &select_cmd[7]);

        // -----------------------------------------
        // 5. ENVIAR SELECT Y RECIBIR SAK
        // -----------------------------------------

        uint8_t sak_response[64] = {0};
        uint8_t sak_length = 0;

        status = MFRC522_Transceive(
            hspi,
            select_cmd,
            9,
            sak_response,
            0,
            &sak_length
        );

        if (status != HAL_OK)
            return status;

        // SAK (1 byte) + CRC_A (2 bytes)
        if (sak_length != 3)
            return HAL_ERROR;

        status = MFRC522_ReadReg(hspi, CONTROL_REG, &control);

        if (status != HAL_OK)
            return status;

        if ((control & 0x07) != 0)
            return HAL_ERROR;

        // -----------------------------------------
        // 6. COMPROBAR CRC_A DEL SAK
        // -----------------------------------------

        uint8_t sak_crc[2];

        MFRC522_CRC_A(sak_response, 1, sak_crc);

        if (sak_response[1] != sak_crc[0] ||
            sak_response[2] != sak_crc[1])
        {
            return HAL_ERROR;
        }

        // -----------------------------------------
        // 7. COMPROBAR SI EL UID ESTA COMPLETO
        // -----------------------------------------

        uint8_t more_levels = (sak_response[0] & 0x04) != 0;

        // El Cascade Tag debe coincidir con la indicacion del SAK
        if (more_levels != has_ct)
            return HAL_ERROR;

        if (!more_levels)
        {
            // UID completo: 4, 7 o 10 bytes
            if (uid_count != 4 &&
                uid_count != 7 &&
                uid_count != 10)
            {
                return HAL_ERROR;
            }

            // Copiar el UID definitivo al array del usuario
            for (uint8_t i = 0; i < uid_count; i++)
            {
                uid[i] = uid_temp[i];
            }

            *uid_length = uid_count;

            return HAL_OK;
        }
    }

    // Se agotaron los tres niveles sin completar el UID
    return HAL_ERROR;
}

HAL_StatusTypeDef MFRC522_DetectAndReadUID(SPI_HandleTypeDef *hspi, uint8_t uid[10], uint8_t *uid_length)
{
    HAL_StatusTypeDef status = MFRC522_Request(hspi);

    if (status != HAL_OK)
        return status;

    return MFRC522_ReadUID(hspi, uid, uid_length);
}
