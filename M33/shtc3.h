/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-06-27     w0602       the first version
 * 2026-07-02     w0602       simplify for fusion
 */
#ifndef __SHTC3_H
#define __SHTC3_H

#include <rtthread.h>

#define SHTC3_I2C_BUS_NAME  "i2c1"
#define SHTC3_ADDR          0x70
#define SHTC3_WAKEUP        0x3517
#define SHTC3_MEAS_T_FIRST  0x7CA2

rt_err_t shtc3_init(void);
rt_err_t shtc3_read(float *temp, float *humi);

#endif
