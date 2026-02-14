

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "pico/binary_info.h"
#include "core_0/lcd_1602_i2c_c0.h"
#include "../core_1/application/my_stdemb.h"

// I2C1を使用（GPIO18=SDA, GPIO19=SCL）
#define LCD_I2C_PORT      i2c1
#define LCD_I2C_SDA       18   // GPIO18 (I2C1 SDA)
#define LCD_I2C_SCL       19   // GPIO19 (I2C1 SCL)
#define LCD_I2C_FREQ      10000  // 10kHz（ESP32と同等の低速設定）




/* ======================================================================
		ACM1602用　LCDへの文字送信
        引数：uint8_t data：送信する文字
        文字列を送信する場合は、lcdPrintを使う
   ====================================================================== */
static void i2cLcdWriteData(uint8_t data)
{
    uint8_t t_data[2] = { LCD_DATA, 0x00 };

    t_data[1] = data;
    i2c_write_timeout_per_char_us(LCD_I2C_PORT, LCD_DEV_ADD, t_data, sizeof(t_data), false, I2C_TIMEOUT);
    sleep_ms(5);
        
}

/* ======================================================================
		ACM1602用　LCDへの文字列送信
        引数：char str：送信する文字
        lcdSetCursorで表示場所を決めない場合、現在のカーソル位置から描画
   ====================================================================== */
void lcdPrint(char* str)
{
    while (*str) {
        i2cLcdWriteData((uint8_t)*str++);
    }
}


/* ======================================================================
		ACM1602用　LCDへのコマンド送信
        引数：char t_command：送信するコマンド
   ====================================================================== */

void i2clcd_writeCommand(char t_command){

    uint8_t t_data[2] = { LCD_CMD, 0x00 };

    t_data[1]=t_command;
    i2c_write_timeout_per_char_us(LCD_I2C_PORT, LCD_DEV_ADD, t_data, sizeof(t_data), false, I2C_TIMEOUT);
    sleep_ms(5);
}

/* ======================================================================
    LCD表示クリア
   ====================================================================== */

void lcd_clear(void) 
{
    i2clcd_writeCommand( ACM_CMD_CLEAR);
}

/* ======================================================================
		ACM1602用　LCDのカーソル位置設定
        引数：col：横の位置、row：縦の位置(1段目、2段目)
   ====================================================================== */
   static void lcdSetCursor(uint8_t col,uint8_t row)
   {
        uint8_t row_offsets[] = { 0x00, 0x40};
       
       if (row > 1) {		//2段目以上はない。
           row = 1;
       }
       i2clcd_writeCommand( ACM_CMD_CUR | (col + row_offsets[row]));
   }


/* ======================================================================
		ACM1602用　初期設定
   ====================================================================== */
void lcdSettingACM1602(void)
{

    /*画面クリア*/
    i2clcd_writeCommand( ACM_CMD_CLEAR);
    /*ファンクション設定*/
    i2clcd_writeCommand( ACM_CMD_FUNC|DATA_8BIT|LINE_2);
    /*ディスプレイＯＮ、CURSOR-ON、blinking-ON*/
    i2clcd_writeCommand( ACM_CMD_DISP|DISP_ON/*|CURSOR_ON|BLINK_CUR*/);
    /*データ書き込み後アドレス加算モード設定*/
    i2clcd_writeCommand( ACM_CMD_ENTRY|SHIFT_ENA);
}

/* ======================================================================
    LCD表示テスト
   ====================================================================== */

void lcdInitDisp(void)
{
    lcdSetCursor(0, 0);		//カーソル位置1行目の左端
    lcdPrint("PICO_W_SDK+ITRON");
    lcdSetCursor(0, 1);		//カーソル位置2行目の左端
    lcdPrint("HYB SYS START!");
}

/* ======================================================================
    ADC値表示（現在未使用だが、既存機能として残す）
   ====================================================================== */
void disp_adc_val(void)
{
    char wgt_str[8],adc_str[8];
    UW adc_val =0;
    UH wgt_val =0;

    //adc_val = getOfsBaseData();
    //wgt_val = getSendWgtDt();

    if(adc_val > 9999999) {
        adc_val = 9999999;
    }
    
    lcdSetCursor(0, 1);
    my_itoa(wgt_val,wgt_str,6); 
    my_itoa(adc_val,adc_str,7); 

    lcdPrint(wgt_str);          /*6*/
    lcdPrint("g ");             /*8*/
    lcdPrint(adc_str);          /*15*/
}

/* ======================================================================
    環境センサ（温度・湿度・気圧）表示
    形式: "23C 50% 1005H" （16文字以内）
   ====================================================================== */
void disp_env_info(const temp_sens_data_t *data)
{
    // センサがどちらもNGなら何もしない
    if (!data->aht_ok && !data->bmp_ok) {
        return;
    }

    // 0.1単位 → 整数部のみ
    int  t  = data->aht_t01 / 10;      // 温度 [℃]
    unsigned int rh = data->aht_rh01 / 10;  // 湿度 [%]
    unsigned int p  = data->bmp_p01 / 10;   // 気圧 [hPa]

    // 2桁温度, 2桁湿度, 4桁気圧を想定
    // 例: "23C 50% 1005H" （16文字内）
    char buf[17];
    snprintf(buf, sizeof(buf), "%2dC %2u%% %4uH", t, rh, p);

    // 行全体を空白でクリアしてからテキストを書き込む
    char line[17];
    memset(line, ' ', 16);
    line[16] = '\0';
    size_t len = strlen(buf);
    if (len > 16) len = 16;
    memcpy(line, buf, len);

    lcdSetCursor(0, 0);   // 1行目左端
    lcdPrint(line);
}

/* ======================================================================
    BTN EVENT
   ====================================================================== */
void disp_sw_zero(void)
{
    lcdSetCursor(0, 0);
    lcdPrint("ZERO BTN PUSH!  ");
}

void disp_sw_span(void)
{
    lcdSetCursor(0, 0);
    lcdPrint("SPAN BTN PUSH!  ");
}

void disp_sw_memory(void)
{
    lcdSetCursor(0, 0);
    lcdPrint("MOMORY BTN PUSH!");
}


/* ======================================================================
		I2C接続LCDのペリフェラル初期化
		I2C1を使用（GPIO18=SDA, GPIO19=SCL）
		LCDが接続されていない場合は失敗しても続行
   ====================================================================== */

int i2cLcdPerfInit(void) 
{
    // 電源投入直後のLCD安定待ち
    sleep_ms(200);

    // I2C1初期化
    i2c_init(LCD_I2C_PORT, LCD_I2C_FREQ);
    gpio_set_function(LCD_I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(LCD_I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(LCD_I2C_SDA);
    gpio_pull_up(LCD_I2C_SCL);

    // LCD初期化を試みる（ACM1602は書き込み専用なので、書き込みで確認）
    // デバイスが応答しない場合は初期化をスキップ
    uint8_t test_cmd[2] = { LCD_CMD, ACM_CMD_CLEAR };
    int ret = i2c_write_timeout_per_char_us(LCD_I2C_PORT, LCD_DEV_ADD, test_cmd, sizeof(test_cmd), false, I2C_TIMEOUT);
    if (ret < 0) {
        // LCDが見つからない場合は失敗を返す（呼び出し側で続行）
        return -1;
    }

    // LCD初期化
    lcdSettingACM1602();
    lcdInitDisp();
    sleep_ms(2000);

    return 0;  // 成功
}
