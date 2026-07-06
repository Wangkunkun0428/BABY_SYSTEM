/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-06-27     w0602       the first version
 */
#ifndef __SHTC3_H
#define __SHTC3_H

#include <rtthread.h>

#include "board.h"

#define SHTC3_I2C_BUS_NAME  "i2c1"
#define SHTC3_ADDR          0x70
#define SHTC3_WAKEUP        0x3517
#define SHTC3_MEAS_T_FIRST  0x7CA2

// 报警配置
#define HUMI_ALARM_THRESH 70.0f
#define ALARM_LED_PIN     134 // 绿色LED P16_6

rt_err_t shtc3_init(void);
rt_err_t shtc3_read(float *temp, float *humi);

#endif
