#include <stdio.h>
#include "pico/stdlib.h"
#include <hardware/flash.h>
#include "hardware/sync.h"
#include "pico/multicore.h"
#include "pico/cyw43_arch.h"
// lwIP
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#include "../core_1/application/hyb_public.h"
#include "../core_1/application/my_stdemb.h"
#include "../core_1/application/temp_sens_task.h"
#include "core_0/lcd_1602_i2c_c0.h"

#define LED_PIN_C0     14              // core0側ステータス用LED GPIO

// 接続先Wi‑Fi AP設定（ユーザ環境に合わせて書き換え）
#define WIFI_SSID      "PE_IOT_GATEWAY_1"
#define WIFI_PASSWORD  "12345678"

static _UH flg_core1_req = 0x0000;


void set_core1_req(_UH flg)
{
    flg_core1_req |= flg;
}

_UH get_core1_req(void)
{
    return flg_core1_req;
}

// ----------------------------------------------------------------------
//  core0: Wi‑Fi初期化＆接続
//  （cyw43_arch_lwip_poll を使用する前提）
// ----------------------------------------------------------------------
static void wifi_init_and_connect(void)
{
    // デバッグ：Wi-Fi初期化に入ったことを通知
    syslog(LOG_INFO, "C0 Wi-Fi: wifi_init_and_connect() enter");

    // CYW43 / lwIP スタック初期化
    if (cyw43_arch_init()) {
        syslog(LOG_WARN, "C0 Wi-Fi: cyw43_arch_init() failed");
        // どうしようもないのでここで停止
        while (true) {
            tight_loop_contents();
        }
    }

    syslog(LOG_INFO, "C0 Wi-Fi: cyw43_arch_init() done");

    cyw43_arch_enable_sta_mode();

    syslog(LOG_INFO, "C0 Wi-Fi: sta mode enabled");

    // -------------------------------
    // 静的IPアドレスを設定
    //  IP      : 192.168.4.15
    //  Netmask : 255.255.255.0
    //  Gateway : 192.168.4.1 （AP側のIPを想定）
    // -------------------------------
    struct netif *netif = netif_default;   // cyw43_arch_init() により初期化済み
    if (netif) {
        ip4_addr_t ipaddr;
        ip4_addr_t netmask;
        ip4_addr_t gw;

        IP4_ADDR(&ipaddr,  192, 168, 4, 15);
        IP4_ADDR(&netmask, 255, 255, 255, 0);
        IP4_ADDR(&gw,      192, 168, 4, 1);

        netif_set_addr(netif, &ipaddr, &netmask, &gw);
        netif_set_up(netif);

        syslog(LOG_INFO, "C0 Wi-Fi: Set static IP 192.168.4.15/24 gw 192.168.4.1");
    } else {
        syslog(LOG_WARN, "C0 Wi-Fi: netif_default is NULL, static IP not set");
    }

    syslog(LOG_INFO, "C0 Wi-Fi: connecting to SSID: %s", WIFI_SSID);
    int rc = cyw43_arch_wifi_connect_timeout_ms(
        WIFI_SSID,
        WIFI_PASSWORD,
        CYW43_AUTH_WPA2_AES_PSK,
        30000   // 30秒タイムアウト
    );

    if (rc) {
        syslog(LOG_WARN, "C0 Wi-Fi: connect failed, status=%d", rc);
        // 失敗してもLCDなどは動かしたいので、そのままメインループへ進む
    } else {
        syslog(LOG_INFO, "C0 Wi-Fi: connected with static IP.");
    }
}


void main_c0(void)
{
    /*c0は停止可能なサブコアとして定義*/
    multicore_lockout_victim_init();

    syslog(LOG_INFO, "C0 main: started (Wi-Fi + LCD loop)");
    
    gpio_init(LED_PIN_C0);                 // GPIO初期化
    gpio_set_dir(LED_PIN_C0, GPIO_OUT);    // GPIOを出力に設定

    // I2C LCD 初期化（I2C1: GPIO18,19）
    // LCDが接続されていない場合は失敗しても続行
    static bool lcd_ok = false;
    if (i2cLcdPerfInit() != 0) {
        syslog(LOG_WARN, "C0 LCD: initialization failed or not connected, continuing without LCD");
        lcd_ok = false;
    } else {
        syslog(LOG_INFO, "C0 LCD: initialized on I2C1 (GPIO18,19)");
        lcd_ok = true;
    }

    // 起動直後に一度だけ環境センサ値をLCDに表示してみる（Wi‑Fi接続に関係なく実行）
    if (lcd_ok) {
        temp_sens_data_t env0;
        temp_sens_get_latest_data(&env0);
        if (env0.aht_ok || env0.bmp_ok) {
            disp_env_info(&env0);
            syslog(LOG_INFO, "C0 LCD: initial env display (T=%d, RH=%u, P=%u)",
                   (int)(env0.aht_t01 / 10),
                   (unsigned int)(env0.aht_rh01 / 10),
                   (unsigned int)(env0.bmp_p01 / 10));
        } else {
            syslog(LOG_INFO, "C0 LCD!!! initial env display skipped (no valid sensor data yet)");
        }
    }

    // Wi‑Fi / lwIP 初期化＆AP接続（Pico W前提）
    wifi_init_and_connect();

    // ------------------------------------------------------------------
    // メインループ
    //  - cyw43_arch_poll() を定期的に呼んで Wi‑Fi / TCP/IP を回す
    //  - core1 (try-kernel) からの表示要求イベントもここで処理
    //  - 一定周期で環境センサ値をLCD 1行目に表示
    // ------------------------------------------------------------------
    while (1) {
        // Wi‑Fi / lwIP のポーリング
        cyw43_arch_poll();
#if 0
        // core1 からのLCD表示イベント処理
        if (flg_core1_req & EVENT_DISP_DATA) {
            disp_adc_val();
            flg_core1_req &= ~EVENT_DISP_DATA;
        }
        if (flg_core1_req & EVENT_SW_ZERO) {
            disp_sw_zero();
            flg_core1_req &= ~EVENT_SW_ZERO;
        }
        if (flg_core1_req & EVENT_SW_SPAN) {
            disp_sw_span();
            flg_core1_req &= ~EVENT_SW_SPAN;
        }
        if (flg_core1_req & EVENT_SW_MEMORY) {
            disp_sw_memory();
            flg_core1_req &= ~EVENT_SW_MEMORY;
        }
#endif
        // 環境センサ値を約1秒ごとにLCD 1行目へ表示
        static int env_counter = 0;
        env_counter++;
        if (lcd_ok && env_counter >= 100) {  // 100 * 10ms = 1秒
            env_counter = 0;
            temp_sens_data_t env;
            temp_sens_get_latest_data(&env);
            syslog(LOG_INFO, "C0 LCD: env raw (seq=%u, aht_ok=%d, bmp_ok=%d, T01=%d, RH01=%u, P01=%u)",
                   (unsigned int)env.seq,
                   (int)env.aht_ok, (int)env.bmp_ok,
                   (int)env.aht_t01,
                   (unsigned int)env.aht_rh01,
                   (unsigned int)env.bmp_p01);
            if (env.aht_ok || env.bmp_ok) {
                disp_env_info(&env);
                syslog(LOG_INFO, "C0 LCD: updated env display (T=%d, RH=%u, P=%u)",
                       (int)(env.aht_t01 / 10),
                       (unsigned int)(env.aht_rh01 / 10),
                       (unsigned int)(env.bmp_p01 / 10));
            }
        }

        // ポーリング間隔
        sleep_ms(10);
    }
}
