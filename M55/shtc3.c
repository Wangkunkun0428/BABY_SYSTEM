/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-06-27     w0602       the first version
 */
#include <rtthread.h>
#include "shtc3.h"
#include <rtdevice.h>
#include "board.h"

static struct rt_i2c_bus_device *i2c_dev = RT_NULL;
static rt_bool_t alarm_flag = RT_FALSE;

static uint8_t crc8(uint8_t *buf, uint8_t len)
{
    uint8_t crc = 0xFF;
    for(uint8_t i=0; i<len; i++)
    {
        crc ^= buf[i];
        for(uint8_t j=0; j<8; j++)
        {
            if(crc & 0x80) crc = (crc << 1)^0x31;
            else crc <<= 1;
        }
    }
    return crc;
}

static rt_err_t write_cmd(uint16_t cmd)
{
    uint8_t buf[2] = {(cmd>>8)&0xFF, cmd&0xFF};
    struct rt_i2c_msg msg;
    msg.addr = SHTC3_ADDR;
    msg.flags = RT_I2C_WR;
    msg.buf = buf;
    msg.len = 2;
    return rt_i2c_transfer(i2c_dev, &msg, 1);
}

rt_err_t shtc3_init(void)
{
    i2c_dev = (struct rt_i2c_bus_device *)rt_device_find(SHTC3_I2C_BUS_NAME);
    if(i2c_dev == RT_NULL)
    {
        rt_kprintf("[SHTC3] I2C总线查找失败\n");
        return -RT_ERROR;
    }
    // 初始化报警LED
    rt_pin_mode(ALARM_LED_PIN, PIN_MODE_OUTPUT);
    rt_pin_write(ALARM_LED_PIN, PIN_LOW);
    rt_kprintf("[SHTC3] 尿不湿湿度传感器初始化成功\n");
    return RT_EOK;
}

rt_err_t shtc3_read(float *temp, float *humi)
{
    uint8_t rx[6] = {0};
    // ========== 修复：拆分I2C读取结构体，消除警告 ==========
    struct rt_i2c_msg rd;
    rd.addr  = SHTC3_ADDR;
    rd.flags = RT_I2C_RD;
    rd.buf   = rx;
    rd.len   = 6;

    write_cmd(SHTC3_WAKEUP);
    rt_thread_mdelay(1);
    if(write_cmd(SHTC3_MEAS_T_FIRST) != 1)
        return -RT_ERROR;
    rt_thread_mdelay(2);
    if(rt_i2c_transfer(i2c_dev, &rd, 1) != 1)
        return -RT_ERROR;
    if(crc8(&rx[0],2)!=rx[2] || crc8(&rx[3],2)!=rx[5])
        return -RT_ERROR;

    uint16_t raw_t = (rx[0]<<8)|rx[1];
    uint16_t raw_h = (rx[3]<<8)|rx[4];
    *temp = -45.0f + 175.0f * raw_t / 65536.0f;
    *humi = 100.0f * raw_h / 65536.0f;

    // 湿度报警逻辑
    if(*humi > HUMI_ALARM_THRESH)
    {
        if(alarm_flag == RT_FALSE)
        {
            rt_kprintf("【报警】尿不湿湿度过高！阈值70%%RH\n");
            rt_pin_write(ALARM_LED_PIN, PIN_HIGH);
            alarm_flag = RT_TRUE;
        }
    }
    else
    {
        if(alarm_flag == RT_TRUE)
        {
            rt_kprintf("【解除】尿不湿湿度恢复正常\n");
            rt_pin_write(ALARM_LED_PIN, PIN_LOW);
            alarm_flag = RT_FALSE;
        }
    }
    return RT_EOK;
}
