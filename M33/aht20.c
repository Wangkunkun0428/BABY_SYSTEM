/*
 * AHT20 driver for Edgi-Talk
 *
 * I2C:   addr 0x38, bus i2c0
 *
 * AHT20 init sequence:
 *   1. Wait 40ms after power-up
 *   2. Read status byte
 *   3. If bit[3]=0, send 0xBE/0x08/0x00, wait 10ms
 *   4. Verify bit[3]=1 (calibrated)
 *
 * Measurement:
 *   1. Send 0xAC/0x33/0x00
 *   2. Poll status bit[7] until 1 (ready), max 80ms
 *   3. Read 7 bytes, verify CRC
 */
#include "aht20.h"
#include <rtdevice.h>

static struct rt_i2c_bus_device *bus = RT_NULL;

/* ---- helpers ---- */
static int wr(uint8_t a, uint8_t b, uint8_t c)
{
    uint8_t d[3] = { a, b, c };
    struct rt_i2c_msg m = { AHT20_ADDR, RT_I2C_WR, 3, d };
    return rt_i2c_transfer(bus, &m, 1);
}

static int rd(uint8_t len, uint8_t *out)
{
    struct rt_i2c_msg m = { AHT20_ADDR, RT_I2C_RD, len, out };
    return rt_i2c_transfer(bus, &m, 1);
}

static uint8_t crc8(uint8_t *d, int n)
{
    uint8_t c = 0xFF;
    for (int i = 0; i < n; i++) {
        c ^= d[i];
        for (int j = 0; j < 8; j++)
            c = (c & 0x80) ? ((c << 1) ^ 0x31) : (c << 1);
    }
    return c;
}

/* ---- API ---- */
rt_err_t aht20_init(void)
{
    bus = (struct rt_i2c_bus_device *)rt_device_find(AHT20_I2C_BUS_NAME);
    if (!bus) { rt_kprintf("[AHT20] no bus\n"); return -RT_ERROR; }

    uint8_t st = 0;
    struct rt_i2c_msg rm = { AHT20_ADDR, RT_I2C_RD, 1, &st };

    /* step 1: read status */
    rd(1, &st);
    rt_kprintf("[AHT20] status=0x%02X\n", st);

    /* step 2: calibrate if needed (bit3 = 0) */
    if (!(st & 0x08)) {
        rt_kprintf("[AHT20] calibrating...\n");
        wr(0xBE, 0x08, 0x00);
        rt_thread_mdelay(10);

        /* re-read status into st */
        rd(1, &st);
        rt_kprintf("[AHT20] after cal: 0x%02X %s\n", st,
                   (st & 0x08) ? "OK" : "FAIL");
    }

    return RT_EOK;
}

rt_err_t aht20_read(float *t, float *h)
{
    /* trigger measurement */
    if (wr(AHT20_CMD_MEAS, 0x33, 0x00) != 1)
        return -RT_ERROR;

    /* poll until bit7 = 1 */
    uint8_t st = 0;
    int ok = 0;
    for (int i = 0; i < 10; i++) {
        rt_thread_mdelay(10);
        rd(1, &st);
        if (st & 0x80) { ok = 1; break; }
    }
    if (!ok) { rt_kprintf("[AHT20] timeout\n"); return -RT_ERROR; }

    /* read 7 bytes */
    uint8_t rx[7] = {0};
    rd(7, rx);

    /* check CRC */
    if (crc8(rx, 6) != rx[6]) {
        rt_kprintf("[AHT20] crc fail\n");
        return -RT_ERROR;
    }

    uint32_t rh = ((uint32_t)rx[1] << 12) | ((uint32_t)rx[2] << 4) | (rx[3] >> 4);
    uint32_t rt = ((uint32_t)(rx[3] & 0x0F) << 16) | ((uint32_t)rx[4] << 8) | rx[5];

    *h = (float)rh / 1048576.0f * 100.0f;
    *t = (float)rt / 1048576.0f * 200.0f - 50.0f;
    return RT_EOK;
}
