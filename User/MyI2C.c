#include "stm32f1xx_hal.h"                  // Device header
#include "stdbool.h"
/*
* @brief  I2C SCL引脚操作函数
* @param  BitValue: 0或1，表示SCL引脚的状态
* @retval None
 */
void MyI2C_W_SCL(uint8_t BitValue)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, (GPIO_PinState)BitValue); // 向SCL引脚写入状态
    HAL_Delay(1); //延时1ms
}
/*
* @brief  I2C SDA引脚操作函数
* @param  BitValue: 0或1，表示SDA引脚的状态
* @retval None
 */
void MyI2C_W_SDA(uint8_t BitValue)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, (GPIO_PinState)BitValue); // 向SDA引脚写入状态
    HAL_Delay(1); //延时1ms
}
/*
* @brief  I2C SDA引脚读取函数
* @param  None
* @retval BitValue: 0或1，表示SDA引脚的状态
 */
uint8_t MyI2C_R_SDA(void)
{
    uint8_t BitValue = 0;
    BitValue = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_11); // 读取PB11引脚的状态
    HAL_Delay(1); //延时1ms
    return BitValue; // 返回读取到的SDA引脚状态
}
/*
* @brief  I2C起始信号函数
* @param  SCL高电平期间SDA由高变低
* @retval None
 */
void MyI2C_Start(void)
{
    MyI2C_W_SDA(1); // 设置SDA为高电平,释放总线
    MyI2C_W_SCL(1); // 设置SCL为高电平
    MyI2C_W_SDA(0); // 先设置SDA为低电平，拉低总线
    MyI2C_W_SCL(0); // 设置SCL为低电平
}
/*
* @brief  I2C停止信号函数
* @param  SCL高电平期间SDA由低变高
* @retval None
 */
void MyI2C_Stop(void)
{
    MyI2C_W_SDA(0); // 设置SDA为低电平，拉低总线,保证总线处于低电平
    MyI2C_W_SCL(1); // 设置SCL为高电平
    MyI2C_W_SDA(1); // 设置SDA为高电平，释放总线
}
/*
*@brief   I2C发送字节函数
* @param  byte: 要发送的字节数据
* @retval None
 */
void MyI2C_SendByte(uint8_t byte)
{
	uint8_t i = 0;
    for (i = 0; i < 8; i++) // 循环8次，发送一个字节
    {
        MyI2C_W_SDA(byte & (0x80>> i )); // 根据当前位的值设置SDA引脚
        MyI2C_W_SCL(1); // 设置SCL为高电平，发送数据
        MyI2C_W_SCL(0); // 设置SCL为低电平，完成一次scl时钟脉冲，准备发送下一位数据
    }
}
/*
* @brief  I2C接收字节函数
* @param  None
* @retval byte: 接收到的字节数据
 */
uint8_t MyI2C_ReceiveByte(void)
{
	uint8_t i = 0;
    uint8_t byte = 0x00;// 初始化接收的字节为0x00
    MyI2C_W_SDA(1); // 主机设置SDA为高电平，释放总线
    for (i = 0; i < 8; i++) // 循环8次，接收一个字节
    {
        MyI2C_W_SCL(1); // 设置SCL为高电平，准备接收数据，为从机提供时序信号
        byte |= (MyI2C_R_SDA() << (7 - i)); // 根据当前位的值设置byte变量
        MyI2C_W_SCL(0); // 设置SCL为低电平，准备接收下一位数据
    }
    return byte; // 返回接收到的字节数据
}
/*
* @brief  I2C发送ACK或NACK函数
* @param  AckBit: 0表示ACK，1表示NACK
* @retval None
 */
void MyI2C_SendAck(uint8_t AckBit)
{
    MyI2C_W_SDA(AckBit); // 设置SDA为ACK或NACK信号
    MyI2C_W_SCL(1); // 设置SCL为高电平，准备发送ACK或NACK信号
    MyI2C_W_SCL(0); // 设置SCL为低电平，完成ACK或NACK信号的发送
}
/*
* @brief  I2C接收ACK函数
* @param  None
* @retval AckBit: 0表示ACK，1表示NACK
 */
uint8_t MyI2C_ReceiveAck(void)
{
    uint8_t AckBit; // 初始化接收的ACK位
    MyI2C_W_SDA(1); // 主机设置SDA为高电平，释放总线,防止主机干扰，同时从机把应答位放在SDA线上
    MyI2C_W_SCL(1); // 设置SCL为高电平，
    AckBit = MyI2C_R_SDA(); // 读取SDA引脚的状态，接收ACK信号，读到0代表从机给出应答，读到1代表从机没有应答
    MyI2C_W_SCL(0); // 设置SCL为低电平，准备下一次接收数据，进入下一个时序单元
    return AckBit; // 返回接收到的字节数据
}
/**
 * @brief  等待从机应答，带超时检测
 * @param  无
 * @retval 1:成功收到ACK, 0:超时未收到
 */
bool MAX30102_WaitAck(void)
{
    uint8_t ucErrTime = 0;
    
    // 等待应答
    while(!MyI2C_ReceiveAck())
    {
        ucErrTime++;
        if(ucErrTime > 200) // 超时阈值
        {
            return 0; // 返回失败
        }
    }
    
    return 1; // 返回成功
}
