#ifndef __SOFTWARE_I2C_H
#define __SOFTWARE_I2C_H

#include "stdint.h"
#include "stdio.h"
#include "string.h"
#include "hal_gpio.h"

// I2C 引脚配置 - 可根据实际需要修改
#define I2C_SCL_PORT   0
#define I2C_SCL_PIN    GPIO_NUM_4
#define I2C_SDA_PORT   0
#define I2C_SDA_PIN    GPIO_NUM_5

// I2C 应答类型
#define I2C_ACK    0
#define I2C_NACK   1

// I2C 读取/写入标志
#define I2C_WRITE  0
#define I2C_READ   1

/**
 * @brief 初始化软件I2C
 */
void Software_I2C_Init(void);

/**
 * @brief I2C起始信号
 */
void Software_I2C_Start(void);

/**
 * @brief I2C停止信号
 */
void Software_I2C_Stop(void);

/**
 * @brief 发送一个字节
 * @param data 要发送的数据
 * @return uint8_t 返回从设备的应答位，0表示ACK，1表示NACK
 */
uint8_t Software_I2C_SendByte(uint8_t data);

/**
 * @brief 接收一个字节
 * @param ack 是否发送ACK，0表示发送ACK，1表示发送NACK
 * @return uint8_t 接收到的数据
 */
uint8_t Software_I2C_ReceiveByte(uint8_t ack);

/**
 * @brief 写入数据到指定设备寄存器
 * @param slave_addr 从设备地址(7位地址，不含读写位)
 * @param reg_addr 寄存器地址
 * @param data 数据指针
 * @param len 数据长度
 * @return int 0表示成功，非0表示失败
 */
int Software_I2C_WriteReg(uint8_t slave_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);

/**
 * @brief 从指定设备寄存器读取数据
 * @param slave_addr 从设备地址(7位地址，不含读写位)
 * @param reg_addr 寄存器地址
 * @param data 数据缓冲区指针
 * @param len 要读取的数据长度
 * @return int 0表示成功，非0表示失败
 */
int Software_I2C_ReadReg(uint8_t slave_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);

/**
 * @brief 直接写入数据到从设备(无寄存器地址)
 * @param slave_addr 从设备地址(7位地址，不含读写位)
 * @param data 数据指针
 * @param len 数据长度
 * @return int 0表示成功，非0表示失败
 */
int Software_I2C_Write(uint8_t slave_addr, uint8_t *data, uint16_t len);

/**
 * @brief 直接从从设备读取数据(无寄存器地址)
 * @param slave_addr 从设备地址(7位地址，不含读写位)
 * @param data 数据缓冲区指针
 * @param len 要读取的数据长度
 * @return int 0表示成功，非0表示失败
 */
int Software_I2C_Read(uint8_t slave_addr, uint8_t *data, uint16_t len);

#endif
