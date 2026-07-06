/*
 * Copyright (c) 2006-2025, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef UI_H
#define UI_H

#include <rtthread.h>

void ui_env_create(void);
void ui_env_update(float temp, float humi);
void ui_baby_update(float temp, float humi);
void ui_baby_set_alarm(rt_bool_t alarm);

#endif
