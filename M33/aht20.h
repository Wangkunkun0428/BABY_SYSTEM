/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-06-27     w0602       the first version
 * 2026-07-02     w0602       use i2c0 bus
 */
#ifndef __AHT20_H
#define __AHT20_H

#include <rtthread.h>

#define AHT20_I2C_BUS_NAME  "i2c1"
#define AHT20_ADDR          0x38
#define AHT20_CMD_RESET     0xBA
#define AHT20_CMD_MEAS     0xAC

float aht20_read_temp(void);
float aht20_read_humi(void);
rt_err_t aht20_init(void);
rt_err_t aht20_read(float *temp, float *humi);

#endif

