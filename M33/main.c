/*
 * Edgi-Talk 尿不湿湿度监测 + 板载扬声器报警
 *
 * 融合：BABY_Temp（传感器监测） + Edgi_Talk_M33_Audio（音频播放）
 *
 * 正常状态：静默
 * 报警状态：向 sound0 写入 int16 方波 PCM，板载扬声器发出 "滴滴" 声
 *   数据路径：sound0 -> sound_transmit() -> I2S -> ES8388 -> 功放(P21.6) -> 扬声器
 *   与 WavPlayer 播 WAV 文件走完全相同的路径
 */

#include <rtthread.h>
#include <rtdevice.h>
#include <board.h>
#include "shtc3.h"
#include "aht20.h"

/* ================== GPIO ================== */
#define LED_BLUE          GET_PIN(16, 5)
#define LED_ALARM         GET_PIN(16, 6)

/* ================== 音频 ================== */
#define SPK_VOL           80

/* 报警方波：16kHz 16bit 单声道，500Hz 方波 */
#define BEEP_RATE         16000
#define BEEP_HALF         16      /* samples / half-cycle */
#define BEEP_AMP          16384   /* int16 50% amplitude */

#define BEEP_MS           250     /* 每声长度 */
#define GAP_MS            100     /* 间隔 */
#define BEEP_NUM          5       /* 几声 */

/* ================== 阈值 ================== */
#define BABY_T_MIN        20
#define BABY_T_MAX        38
#define DIAPER_H_MAX      70
#define ENV_T_MIN         18
#define ENV_T_MAX         45
#define ENV_H_MAX         75

#define IVAL_MS           3000    /* 采样间隔 */

static rt_device_t spk = RT_NULL;

/* rt_kprintf 不支持 %f，用整数打印 */
static void print_th(const char *tag, float t, float h)
{
    int ti = (int)(t * 10);
    int hi = (int)(h * 10);
    if (ti < 0) {
        ti = -ti;
        rt_kprintf("%s: T=-%d.%dC  H=%d.%d%%",
            tag, ti / 10, ti % 10, hi / 10, hi % 10);
    } else {
        rt_kprintf("%s: T=%d.%dC  H=%d.%d%%",
            tag, ti / 10, ti % 10, hi / 10, hi % 10);
    }
}

/* ================== 扬声器播放方波报警音 ================== */
static void beep_once(int dur_ms)
{
    if (!spk) return;

    int total = BEEP_RATE * dur_ms / 1000;
    int sent  = 0;

    #define BUF_N  512
    int16_t buf[BUF_N];

    while (sent < total) {
        int n = total - sent;
        if (n > BUF_N) n = BUF_N;
        for (int i = 0; i < n; i++) {
            int phase = ((sent + i) / BEEP_HALF) & 1;
            buf[i] = phase ? BEEP_AMP : -BEEP_AMP;
        }
        rt_device_write(spk, 0, buf, n * sizeof(int16_t));
        sent += n;
    }
}

static void alarm_sound(void)
{
    rt_kprintf(">>> ALARM SOUND <<<\n");
    for (int i = 0; i < BEEP_NUM; i++) {
        rt_pin_write(LED_ALARM, 1);
        beep_once(BEEP_MS);
        rt_pin_write(LED_ALARM, 0);
        if (i < BEEP_NUM - 1)
            rt_thread_mdelay(GAP_MS);
    }
}

/* ================== main ================== */
int main(void)
{
    rt_kprintf("=== Edgi-Talk Diaper Monitor ===\n");

    /* GPIO */
    rt_pin_mode(LED_BLUE,  PIN_MODE_OUTPUT); rt_pin_write(LED_BLUE,  1);
    rt_pin_mode(LED_ALARM, PIN_MODE_OUTPUT); rt_pin_write(LED_ALARM, 0);

    /* 扬声器 */
    spk = rt_device_find("sound0");
    if (spk) {
        struct rt_audio_caps c = { AUDIO_TYPE_MIXER, AUDIO_MIXER_VOLUME, {SPK_VOL} };
        rt_device_control(spk, AUDIO_CTL_CONFIGURE, &c);
        rt_device_open(spk, RT_DEVICE_OFLAG_WRONLY);
        rt_kprintf("[OK] sound0\n");
    } else {
        rt_kprintf("[ERR] sound0\n");
    }

    /* 传感器 */
    if (shtc3_init() == RT_EOK)
        rt_kprintf("[OK] SHTC3\n");
    if (aht20_init() == RT_EOK)
        rt_kprintf("[OK] AHT20\n");

    rt_kprintf("[SYS] Ready. H_max=%d%%\n\n", DIAPER_H_MAX);
    rt_thread_mdelay(500);

    float       bt, bh, et, eh;
    int         cnt  = 0;
    rt_tick_t   last = rt_tick_get();

    while (1) {
        if (rt_tick_get() - last >= rt_tick_from_millisecond(IVAL_MS)) {
            last = rt_tick_get();
            rt_bool_t alarm = RT_FALSE;
            cnt++;
            rt_kprintf("\n--- [%d] ---\n", cnt);

            /* SHTC3 尿不湿 */
            if (shtc3_read(&bt, &bh) == RT_EOK) {
                print_th("SHTC3", bt, bh);
                if (bt < BABY_T_MIN || bt > BABY_T_MAX || bh > DIAPER_H_MAX) {
                    alarm = RT_TRUE;
                    rt_kprintf(bh > DIAPER_H_MAX ? " WET!\n" : " TEMP!\n");
                } else rt_kprintf(" OK\n");
            } else rt_kprintf("SHTC3: FAIL\n");

            /* AHT20 环境 */
            if (aht20_read(&et, &eh) == RT_EOK) {
                print_th("AHT20", et, eh);
                if (et < ENV_T_MIN || et > ENV_T_MAX || eh > ENV_H_MAX)
                    { alarm = RT_TRUE; rt_kprintf(" WARN\n"); }
                else rt_kprintf(" OK\n");
            } else {
                rt_kprintf("AHT20: FAIL\n");
            }

            if (alarm) {
                rt_kprintf(">>> ALARM! <<<\n");
                alarm_sound();
            }
        }
        rt_thread_mdelay(50);
    }
    return 0;
}
