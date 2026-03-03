#ifndef __MY_I2C_H
#define __MY_I2C_H
#include "stm32f1xx_hal.h"                  // Device header

void MyI2C_Start(void);
void MyI2C_Stop(void);
void MyI2C_SendByte(uint8_t byte);
uint8_t MyI2C_ReceiveByte(void);
void MyI2C_SendAck(uint8_t AckBit);
uint8_t MyI2C_ReceiveAck(void);
uint8_t MAX30102_WaitAck(void);

#endif // !__MY_I2C_H
