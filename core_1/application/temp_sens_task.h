#ifndef TEMP_SENS_TASK_H
#define TEMP_SENS_TASK_H

#include "typedef.h"

// ==== データ構造定義 ====
// core0側のWi-Fiタスクに送信するセンサーデータ構造体
typedef struct temp_sens_data {
    H aht_t01;      // AHT温度（0.1℃単位、例：253 = 25.3℃）
    UH aht_rh01;    // AHT湿度（0.1%単位、例：482 = 48.2%）
    H bmp_t01;      // BMP温度（0.1℃単位、例：251 = 25.1℃）
    UW bmp_p01;     // BMP気圧（0.1hPa単位、例：100845 = 10084.5hPa）
    B aht_ok;       // 今回のAHT測定成功フラグ
    B bmp_ok;       // 今回のBMP測定成功フラグ
    UW seq;         // 送信ごとにインクリメントする連番
} temp_sens_data_t;

// ==== 公開関数 ====
void initTempSensTask(void);  // 温度センサタスク起動
void temp_sens_get_latest_data(temp_sens_data_t *data);  // 最新センサデータ取得

#endif /* TEMP_SENS_TASK_H */
