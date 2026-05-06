#include "software_I2C.h"

// 延时函数 - 用于I2C时序控制
static void I2C_Delay(void)
{
    // 简单的延时，可根据实际CPU频率调整
    // 标准I2C速度为100kHz，快速模式为400kHz
    for (volatile int i = 0; i < 10; i++);
}

// SCL线操作
static void I2C_Set_SCL(uint8_t bit_value)
{
    gpio_hal_set_level(I2C_SCL_PORT, I2C_SCL_PIN, bit_value);
    gpio_hal_write_update();
}

// SDA线操作（输出模式）
static void I2C_Set_SDA(uint8_t bit_value)
{
    gpio_hal_set_level(I2C_SDA_PORT, I2C_SDA_PIN, bit_value);
    gpio_hal_write_update();
}

// SDA线读取（输入模式）
static uint8_t I2C_Read_SDA(void)
{
    uint8_t level;
    gpio_hal_read_update();
    level = gpio_hal_get_level(I2C_SDA_PORT, I2C_SDA_PIN);
    return level;
}

// 设置SDA为输出模式
static void I2C_SDA_Output(void)
{
    gpio_hal_output_enable(I2C_SDA_PORT, I2C_SDA_PIN);
}

// 设置SDA为输入模式
static void I2C_SDA_Input(void)
{
    gpio_hal_input_enable(I2C_SDA_PORT, I2C_SDA_PIN);
}

/**
 * @brief 初始化软件I2C
 */
void Software_I2C_Init(void)
{
    // 设置SCL和SDA为输出模式
    gpio_hal_output_enable(I2C_SCL_PORT, I2C_SCL_PIN);
    I2C_SDA_Output();
    
    // 初始状态：SCL和SDA都为高电平（空闲状态）
    I2C_Set_SCL(1);
    I2C_Set_SDA(1);
    gpio_hal_write_update();
}

/**
 * @brief I2C起始信号
 * 在SCL高电平期间，SDA产生下降沿
 */
void Software_I2C_Start(void)
{
    I2C_SDA_Output();
    
    I2C_Set_SDA(1);
    I2C_Set_SCL(1);
    I2C_Delay();
    
    I2C_Set_SDA(0);
    I2C_Delay();
    
    I2C_Set_SCL(0);
    I2C_Delay();
}

/**
 * @brief I2C停止信号
 * 在SCL高电平期间，SDA产生上升沿
 */
void Software_I2C_Stop(void)
{
    I2C_SDA_Output();
    
    I2C_Set_SCL(0);
    I2C_Set_SDA(0);
    I2C_Delay();
    
    I2C_Set_SCL(1);
    I2C_Delay();
    
    I2C_Set_SDA(1);
    I2C_Delay();
}

/**
 * @brief 发送一个字节
 * @param data 要发送的数据
 * @return uint8_t 返回从设备的应答位，0表示ACK，1表示NACK
 */
uint8_t Software_I2C_SendByte(uint8_t data)
{
    uint8_t ack;
    
    I2C_SDA_Output();
    
    // 发送8位数据
    for (int i = 0; i < 8; i++)
    {
        I2C_Set_SCL(0);
        I2C_Delay();
        
        // 从高位开始发送
        I2C_Set_SDA((data >> 7) & 0x01);
        data <<= 1;
        I2C_Delay();
        
        I2C_Set_SCL(1);
        I2C_Delay();
    }
    
    // 第9个时钟周期读取ACK/NACK
    I2C_Set_SCL(0);
    I2C_Delay();
    
    I2C_SDA_Input();  // 释放SDA线，准备读取ACK
    I2C_Delay();
    
    I2C_Set_SCL(1);
    I2C_Delay();
    
    ack = I2C_Read_SDA();  // 读取ACK位
    
    I2C_Set_SCL(0);
    I2C_Delay();
    
    I2C_SDA_Output();
    
    return ack;
}

/**
 * @brief 接收一个字节
 * @param ack 是否发送ACK，0表示发送ACK，1表示发送NACK
 * @return uint8_t 接收到的数据
 */
uint8_t Software_I2C_ReceiveByte(uint8_t ack)
{
    uint8_t data = 0;
    
    I2C_SDA_Input();  // 设置为输入模式接收数据
    
    for (int i = 0; i < 8; i++)
    {
        I2C_Set_SCL(0);
        I2C_Delay();
        
        I2C_Set_SCL(1);
        I2C_Delay();
        
        data <<= 1;
        if (I2C_Read_SDA())
        {
            data |= 0x01;
        }
    }
    
    // 发送ACK或NACK
    I2C_SDA_Output();
    I2C_Set_SCL(0);
    I2C_Delay();
    
    I2C_Set_SDA(ack);  // 0 = ACK, 1 = NACK
    I2C_Delay();
    
    I2C_Set_SCL(1);
    I2C_Delay();
    
    I2C_Set_SCL(0);
    I2C_Delay();
    
    return data;
}

/**
 * @brief 写入数据到指定设备寄存器
 */
int Software_I2C_WriteReg(uint8_t slave_addr, uint8_t reg_addr, uint8_t *data, uint16_t len)
{
    // 发送起始信号
    Software_I2C_Start();
    
    // 发送从设备地址 + 写标志
    if (Software_I2C_SendByte((slave_addr << 1) | I2C_WRITE) != I2C_ACK)
    {
        Software_I2C_Stop();
        return -1;
    }
    
    // 发送寄存器地址
    if (Software_I2C_SendByte(reg_addr) != I2C_ACK)
    {
        Software_I2C_Stop();
        return -1;
    }
    
    // 发送数据
    for (uint16_t i = 0; i < len; i++)
    {
        if (Software_I2C_SendByte(data[i]) != I2C_ACK)
        {
            Software_I2C_Stop();
            return -1;
        }
    }
    
    // 发送停止信号
    Software_I2C_Stop();
    
    return 0;
}

/**
 * @brief 从指定设备寄存器读取数据
 */
int Software_I2C_ReadReg(uint8_t slave_addr, uint8_t reg_addr, uint8_t *data, uint16_t len)
{
    // 发送起始信号
    Software_I2C_Start();
    
    // 发送从设备地址 + 写标志
    if (Software_I2C_SendByte((slave_addr << 1) | I2C_WRITE) != I2C_ACK)
    {
        Software_I2C_Stop();
        return -1;
    }
    
    // 发送寄存器地址
    if (Software_I2C_SendByte(reg_addr) != I2C_ACK)
    {
        Software_I2C_Stop();
        return -1;
    }
    
    // 重新发送起始信号（重复起始条件）
    Software_I2C_Start();
    
    // 发送从设备地址 + 读标志
    if (Software_I2C_SendByte((slave_addr << 1) | I2C_READ) != I2C_ACK)
    {
        Software_I2C_Stop();
        return -1;
    }
    
    // 读取数据
    for (uint16_t i = 0; i < len; i++)
    {
        // 最后一个字节发送NACK，其他发送ACK
        if (i == len - 1)
        {
            data[i] = Software_I2C_ReceiveByte(I2C_NACK);
        }
        else
        {
            data[i] = Software_I2C_ReceiveByte(I2C_ACK);
        }
    }
    
    // 发送停止信号
    Software_I2C_Stop();
    
    return 0;
}

/**
 * @brief 直接写入数据到从设备(无寄存器地址)
 */
int Software_I2C_Write(uint8_t slave_addr, uint8_t *data, uint16_t len)
{
    // 发送起始信号
    Software_I2C_Start();
    
    // 发送从设备地址 + 写标志
    if (Software_I2C_SendByte((slave_addr << 1) | I2C_WRITE) != I2C_ACK)
    {
        Software_I2C_Stop();
        return -1;
    }
    
    // 发送数据
    for (uint16_t i = 0; i < len; i++)
    {
        if (Software_I2C_SendByte(data[i]) != I2C_ACK)
        {
            Software_I2C_Stop();
            return -1;
        }
    }
    
    // 发送停止信号
    Software_I2C_Stop();
    
    return 0;
}

/**
 * @brief 直接从从设备读取数据(无寄存器地址)
 */
int Software_I2C_Read(uint8_t slave_addr, uint8_t *data, uint16_t len)
{
    // 发送起始信号
    Software_I2C_Start();
    
    // 发送从设备地址 + 读标志
    if (Software_I2C_SendByte((slave_addr << 1) | I2C_READ) != I2C_ACK)
    {
        Software_I2C_Stop();
        return -1;
    }
    
    // 读取数据
    for (uint16_t i = 0; i < len; i++)
    {
        // 最后一个字节发送NACK，其他发送ACK
        if (i == len - 1)
        {
            data[i] = Software_I2C_ReceiveByte(I2C_NACK);
        }
        else
        {
            data[i] = Software_I2C_ReceiveByte(I2C_ACK);
        }
    }
    
    // 发送停止信号
    Software_I2C_Stop();
    
    return 0;
}
