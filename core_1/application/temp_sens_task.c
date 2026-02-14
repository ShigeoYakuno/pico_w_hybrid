// core_1/application/temp_sens_task.c
// AHT20 + BMP280 センサ統合タスク（try-kernel版）

#include <trykernel.h>
#include "temp_sens_task.h"
#include "my_stdemb.h"
#include "hyb_public.h"
#include <hardware/i2c.h>
#include <hardware/gpio.h>
#include <string.h>

// ==== ハードウェア設定 ====
// センサ用I2Cとして I2C0 を使用（GPIO8=SDA, GPIO9=SCL）
#define TEMP_SENS_I2C_PORT      i2c0
#define TEMP_SENS_I2C_SDA       8   // GPIO8  (I2C0 SDA)
#define TEMP_SENS_I2C_SCL       9   // GPIO9  (I2C0 SCL)
#define TEMP_SENS_I2C_FREQ      10000   // 10kHz（ESP32と同等の低速設定）

// ==== AHT20 定義 ====
#define AHT20_I2C_ADDR          0x38
#define AHT20_CMD_CALIBRATE     0xE1
#define AHT20_CMD_TRIGGER       0xAC
#define AHT20_CMD_SOFTRESET     0xBA
#define AHT20_STATUS_BUSY       0x80
#define AHT20_STATUS_CALIBRATED 0x08

// ==== BMP280 定義 ====
#define BMP280_I2C_ADDR         0x77
#define BMP280_REGISTER_CHIPID  0xD0
#define BMP280_REGISTER_VERSION 0xD1
#define BMP280_REGISTER_SOFTRESET 0xE0
#define BMP280_REGISTER_STATUS  0xF3
#define BMP280_REGISTER_CONTROL 0xF4
#define BMP280_REGISTER_CONFIG  0xF5
#define BMP280_REGISTER_PRESSUREDATA 0xF7
#define BMP280_REGISTER_TEMPDATA 0xFA
#define BMP280_REGISTER_DIG_T1  0x88
#define BMP280_REGISTER_DIG_T2  0x8A
#define BMP280_REGISTER_DIG_T3  0x8C
#define BMP280_REGISTER_DIG_P1  0x8E
#define BMP280_REGISTER_DIG_P2  0x90
#define BMP280_REGISTER_DIG_P3  0x92
#define BMP280_REGISTER_DIG_P4  0x94
#define BMP280_REGISTER_DIG_P5  0x96
#define BMP280_REGISTER_DIG_P6  0x98
#define BMP280_REGISTER_DIG_P7  0x9A
#define BMP280_REGISTER_DIG_P8  0x9C
#define BMP280_REGISTER_DIG_P9  0x9E
#define BMP280_CHIPID           0x58

#define BMP280_MODE_SLEEP       0x00
#define BMP280_MODE_FORCED      0x01
#define BMP280_MODE_NORMAL      0x03

static ID s_task_id = 0;
static B s_i2c_initialized = FALSE;

/* センサタスク用スタック（ADCタスクと同程度のサイズ） */
#define STKSZ_TEMP   1024
static UW tskstk_temp[STKSZ_TEMP/sizeof(UW)];

// BMP280補正係数
typedef struct {
    UH dig_T1;
    H dig_T2;
    H dig_T3;
    UH dig_P1;
    H dig_P2;
    H dig_P3;
    H dig_P4;
    H dig_P5;
    H dig_P6;
    H dig_P7;
    H dig_P8;
    H dig_P9;
} bmp280_calib_data_t;

static bmp280_calib_data_t s_bmp280_calib;

// データ保持用
static temp_sens_data_t s_last_data = {0};

// ==== 前方宣言 ====
static B i2c_bus_init(void);
static B aht20_init(void);
static B aht20_read(H *temp, UH *humidity);
static B bmp280_init(void);
static B bmp280_read(H *temp, UW *pressure);
static void temp_sens_task_entry(void *exinf);

// ==== I2C初期化 ====
static B i2c_bus_init(void)
{
    if (s_i2c_initialized) {
        return TRUE;
    }

    // I2C1初期化
    i2c_init(TEMP_SENS_I2C_PORT, TEMP_SENS_I2C_FREQ);
    gpio_set_function(TEMP_SENS_I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(TEMP_SENS_I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(TEMP_SENS_I2C_SDA);
    gpio_pull_up(TEMP_SENS_I2C_SCL);

    s_i2c_initialized = TRUE;
    return TRUE;
}

// ==== AHT20 I2C helper ====
static B aht20_write(const UB *data, UH len)
{
    int ret = i2c_write_blocking(TEMP_SENS_I2C_PORT, AHT20_I2C_ADDR, data, len, false);
    return (ret == len) ? TRUE : FALSE;
}

static B aht20_read_status(UB *status)
{
    int ret = i2c_read_blocking(TEMP_SENS_I2C_PORT, AHT20_I2C_ADDR, status, 1, false);
    return (ret == 1) ? TRUE : FALSE;
}

static B aht20_read_data(UB *data, UH len)
{
    int ret = i2c_read_blocking(TEMP_SENS_I2C_PORT, AHT20_I2C_ADDR, data, len, false);
    return (ret == len) ? TRUE : FALSE;
}

// ==== AHT20初期化 ====
static B aht20_init(void)
{
    // 電源投入直後のセンサ安定待ち（cold boot 対策）
    tk_dly_tsk(200);

    // ソフトリセット
    UB cmd = AHT20_CMD_SOFTRESET;
    if (!aht20_write(&cmd, 1)) {
        return FALSE;
    }
    tk_dly_tsk(20);  // 20ms待機

    // ビジー解除待ち
    UB status;
    INT retry = 10;
    while (retry-- > 0) {
        if (aht20_read_status(&status)) {
            if (!(status & AHT20_STATUS_BUSY)) {
                break;
            }
        }
        tk_dly_tsk(10);
    }

    // キャリブレーション
    UB cal_cmd[3] = {AHT20_CMD_CALIBRATE, 0x08, 0x00};
    aht20_write(cal_cmd, 3);  // 新しいAHT20では成功しない場合があるが続行

    // キャリブレーション完了待ち
    retry = 10;
    while (retry-- > 0) {
        if (aht20_read_status(&status)) {
            if (!(status & AHT20_STATUS_BUSY)) {
                if (status & AHT20_STATUS_CALIBRATED) {
                    return TRUE;
                }
            }
        }
        tk_dly_tsk(10);
    }

    // キャリブレーションが確認できない場合でも続行（動作する場合がある）
    return TRUE;
}

// ==== AHT20測定 ====
static B aht20_read(H *temp, UH *humidity)
{
    // トリガーコマンド送信
    UB trigger_cmd[3] = {AHT20_CMD_TRIGGER, 0x33, 0x00};
    if (!aht20_write(trigger_cmd, 3)) {
        return FALSE;
    }

    // 測定完了待ち（最大80ms）
    UB status;
    INT retry = 10;
    while (retry-- > 0) {
        if (aht20_read_status(&status)) {
            if (!(status & AHT20_STATUS_BUSY)) {
                break;
            }
        }
        tk_dly_tsk(10);
    }

    // データ読み取り（6バイト: status + 5バイトデータ）
    UB data[6];
    if (!aht20_read_data(data, 6)) {
        return FALSE;
    }

    // データ解析
    UW h_raw = ((UW)data[1] << 12) | ((UW)data[2] << 4) | ((UW)data[3] >> 4);
    UW t_raw = (((UW)data[3] & 0x0F) << 16) | ((UW)data[4] << 8) | (UW)data[5];

    // 変換式（固定小数点0.1単位）
    *humidity = (UH)((h_raw * 1000) >> 20);  // 0.1%単位

    // 温度 = (t_raw * 200) / (1 << 20) - 50 → 0.1℃単位にするため10倍
    W t_calc = (W)((t_raw * 2000) >> 20) - 500;  // 0.1℃単位（500 = 50.0℃ * 10）
    *temp = (H)t_calc;

    return TRUE;
}

// ==== BMP280 I2C helper ====
static B bmp280_write_reg(UB reg, UB value)
{
    UB data[2] = {reg, value};
    int ret = i2c_write_blocking(TEMP_SENS_I2C_PORT, BMP280_I2C_ADDR, data, 2, false);
    return (ret == 2) ? TRUE : FALSE;
}

static B bmp280_read_reg(UB reg, UB *value)
{
    int ret = i2c_write_blocking(TEMP_SENS_I2C_PORT, BMP280_I2C_ADDR, &reg, 1, true);
    if (ret != 1) return FALSE;
    ret = i2c_read_blocking(TEMP_SENS_I2C_PORT, BMP280_I2C_ADDR, value, 1, false);
    return (ret == 1) ? TRUE : FALSE;
}

static B bmp280_read_regs(UB reg, UB *data, UH len)
{
    int ret = i2c_write_blocking(TEMP_SENS_I2C_PORT, BMP280_I2C_ADDR, &reg, 1, true);
    if (ret != 1) return FALSE;
    ret = i2c_read_blocking(TEMP_SENS_I2C_PORT, BMP280_I2C_ADDR, data, len, false);
    return (ret == len) ? TRUE : FALSE;
}

static UH read16_LE(const UB *data)
{
    return ((UH)data[1] << 8) | (UH)data[0];
}

static H readS16_LE(const UB *data)
{
    return (H)read16_LE(data);
}

// ==== BMP280補正係数読み取り ====
static B bmp280_read_calibration(void)
{
    UB cal_data[24];
    if (!bmp280_read_regs(BMP280_REGISTER_DIG_T1, cal_data, 24)) {
        return FALSE;
    }

    s_bmp280_calib.dig_T1 = read16_LE(&cal_data[0]);
    s_bmp280_calib.dig_T2 = readS16_LE(&cal_data[2]);
    s_bmp280_calib.dig_T3 = readS16_LE(&cal_data[4]);

    s_bmp280_calib.dig_P1 = read16_LE(&cal_data[6]);
    s_bmp280_calib.dig_P2 = readS16_LE(&cal_data[8]);
    s_bmp280_calib.dig_P3 = readS16_LE(&cal_data[10]);
    s_bmp280_calib.dig_P4 = readS16_LE(&cal_data[12]);
    s_bmp280_calib.dig_P5 = readS16_LE(&cal_data[14]);
    s_bmp280_calib.dig_P6 = readS16_LE(&cal_data[16]);
    s_bmp280_calib.dig_P7 = readS16_LE(&cal_data[18]);
    s_bmp280_calib.dig_P8 = readS16_LE(&cal_data[20]);
    s_bmp280_calib.dig_P9 = readS16_LE(&cal_data[22]);

    return TRUE;
}

// ==== BMP280初期化 ====
static B bmp280_init(void)
{
    // チップID確認
    UB chipid;
    if (!bmp280_read_reg(BMP280_REGISTER_CHIPID, &chipid)) {
        return FALSE;
    }
    if (chipid != BMP280_CHIPID) {
        syslog(LOG_WARN, "C1 BMP280: chip ID mismatch 0x%02X (expected 0x%02X)", chipid, BMP280_CHIPID);
        return FALSE;
    }

    // 補正係数読み取り
    if (!bmp280_read_calibration()) {
        return FALSE;
    }

    // 設定: Forced mode, Temp x1, Press x1
    // CONTROL: [osrs_t=001][osrs_p=001][mode=01] = 0x27
    bmp280_write_reg(BMP280_REGISTER_CONTROL, 0x27);

    // CONFIG: [t_sb=000][filter=000][spi3w_en=0] = 0x00
    bmp280_write_reg(BMP280_REGISTER_CONFIG, 0x00);

    tk_dly_tsk(100);

    return TRUE;
}

// ==== BMP280測定 ====
static B bmp280_read(H *temp, UW *pressure)
{
    // Forced modeで測定トリガー
    bmp280_write_reg(BMP280_REGISTER_CONTROL, 0x27);
    tk_dly_tsk(10);  // 測定完了待ち

    // データ読み取り（6バイト: Press(3) + Temp(3)）
    UB data[6];
    if (!bmp280_read_regs(BMP280_REGISTER_PRESSUREDATA, data, 6)) {
        return FALSE;
    }

    // 生データ取得
    UW press_raw = ((UW)data[0] << 12) | ((UW)data[1] << 4) | ((UW)data[2] >> 4);
    UW temp_raw = ((UW)data[3] << 12) | ((UW)data[4] << 4) | ((UW)data[5] >> 4);

    // 温度補正計算（BMP280補正式）
    W var1, var2, t_fine;
    var1 = ((((W)temp_raw >> 3) - ((W)s_bmp280_calib.dig_T1 << 1)) *
            (W)s_bmp280_calib.dig_T2) >> 11;
    var2 = (((((W)temp_raw >> 4) - (W)s_bmp280_calib.dig_T1) *
             (((W)temp_raw >> 4) - (W)s_bmp280_calib.dig_T1) >> 12) *
            (W)s_bmp280_calib.dig_T3) >> 14;
    t_fine = var1 + var2;
    // 0.1℃単位にするため、10で割る
    W t_calc_01c = ((t_fine * 5 + 128) >> 8) / 10;
    *temp = (H)t_calc_01c;

    // 気圧補正計算（BMP280補正式）
    // 64bit計算が必要なので、簡略化版を使用
    D var1_p, var2_p, p;
    var1_p = ((D)t_fine) - 128000;
    var2_p = var1_p * var1_p * (D)s_bmp280_calib.dig_P6;
    var2_p = var2_p + ((var1_p * (D)s_bmp280_calib.dig_P5) << 17);
    var2_p = var2_p + (((D)s_bmp280_calib.dig_P4) << 35);
    var1_p = ((var1_p * var1_p * (D)s_bmp280_calib.dig_P3) >> 8) +
             ((var1_p * (D)s_bmp280_calib.dig_P2) << 12);
    var1_p = ((((D)1) << 47) + var1_p) * ((D)s_bmp280_calib.dig_P1) >> 33;
    
    if (var1_p == 0) {
        return FALSE;  // ゼロ除算回避
    }
    
    p = 1048576 - (D)press_raw;
    p = (((p << 31) - var2_p) * 3125) / var1_p;
    var1_p = (((D)s_bmp280_calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2_p = (((D)s_bmp280_calib.dig_P8) * p) >> 19;
    p = ((p + var1_p + var2_p) >> 8) + (((D)s_bmp280_calib.dig_P7) << 4);
    
    // 0.1hPa単位にする
    *pressure = (UW)((p * 10) / 25600);  // 0.1hPa単位

    return TRUE;
}

// ==== 最新センサデータ取得関数 ====
void temp_sens_get_latest_data(temp_sens_data_t *data)
{
    if (data) {
        *data = s_last_data;
    }
}

// ==== タスクエントリ ====
static void temp_sens_task_entry(void *exinf)
{
    static UW seq = 0;

    while (1) {
        temp_sens_data_t data = {0};
        data.seq = seq++;

        // AHT20測定
        H aht_temp = 0;
        UH aht_humidity = 0;
        if (aht20_read(&aht_temp, &aht_humidity)) {
            data.aht_t01 = aht_temp;
            data.aht_rh01 = aht_humidity;
            data.aht_ok = TRUE;
            s_last_data.aht_t01 = aht_temp;
            s_last_data.aht_rh01 = aht_humidity;
        } else {
            syslog(LOG_WARN, "C1 AHT20: read failed, using last value");
            data.aht_t01 = s_last_data.aht_t01;
            data.aht_rh01 = s_last_data.aht_rh01;
            data.aht_ok = FALSE;
        }

        // BMP280測定
        H bmp_temp = 0;
        UW bmp_pressure = 0;
        if (bmp280_read(&bmp_temp, &bmp_pressure)) {
            data.bmp_t01 = bmp_temp;
            data.bmp_p01 = bmp_pressure;
            data.bmp_ok = TRUE;
        } else {
            syslog(LOG_WARN, "C1 BMP280: read failed, using last value");
            data.bmp_t01 = s_last_data.bmp_t01;
            data.bmp_p01 = s_last_data.bmp_p01;
            data.bmp_ok = FALSE;
        }

        // TODO: core0側のWi-Fiタスクにデータを送信する仕組みを追加
        // （現時点ではログ出力のみ）

        // UARTにログ出力（2秒ごと）
        // 温度・湿度・気圧は実際の単位で表示（例：234 -> 23.4℃）
        W aht_t_whole  = data.aht_t01 / 10;
        W aht_t_frac   = (data.aht_t01 >= 0) ? (data.aht_t01 % 10) : -(data.aht_t01 % 10);
        UW aht_rh_whole = data.aht_rh01 / 10;
        UW aht_rh_frac  = data.aht_rh01 % 10;
        W bmp_t_whole  = data.bmp_t01 / 10;
        W bmp_t_frac   = (data.bmp_t01 >= 0) ? (data.bmp_t01 % 10) : -(data.bmp_t01 % 10);
        UW bmp_p_whole = data.bmp_p01 / 10;
        UW bmp_p_frac  = data.bmp_p01 % 10;

        syslog(LOG_INFO,
               "C1 TEMP: AHT T=%d.%01dC RH=%u.%01u%% BMP T=%d.%01dC P=%u.%01uhPa [seq=%u aht_ok=%s bmp_ok=%s]",
               aht_t_whole, (UW)aht_t_frac,
               aht_rh_whole, aht_rh_frac,
               bmp_t_whole, (UW)bmp_t_frac,
               bmp_p_whole, bmp_p_frac,
               (UW)data.seq,
               data.aht_ok ? "OK" : "NG",
               data.bmp_ok ? "OK" : "NG");

        // コア間共有用の最新データスナップショットを更新
        // （値・フラグ・seq をまとめてコピー）
        s_last_data = data;

        // 2秒周期待機
        tk_dly_tsk(2000);
    }
}

// ==== 公開関数 ====
void initTempSensTask(void)
{
    if (s_task_id != 0) {
        return;  // 既に起動済み
    }

    // I2C初期化
    if (!i2c_bus_init()) {
        syslog(LOG_WARN, "C1 TEMP: I2C bus initialization failed");
        return;
    }

    // AHT20初期化（失敗してもタスク自体は起動する）
    if (!aht20_init()) {
        syslog(LOG_WARN, "C1 TEMP: AHT20 initialization failed");
    } else {
        syslog(LOG_INFO, "C1 TEMP: AHT20 initialized");
    }

    // BMP280初期化（失敗してもタスク自体は起動する）
    if (!bmp280_init()) {
        syslog(LOG_WARN, "C1 TEMP: BMP280 initialization failed");
    } else {
        syslog(LOG_INFO, "C1 TEMP: BMP280 initialized");
    }

    // 初期データ初期化
    memset(&s_last_data, 0, sizeof(s_last_data));
    s_last_data.seq = 0;

    // タスク作成（ADCタスクと同様にユーザスタックを割り当て）
    T_CTSK ctsk = {
        .tskatr = TA_HLNG | TA_RNG3 | TA_USERBUF,
        .task   = temp_sens_task_entry,
        .itskpri = 3,                 // 優先度3
        .stksz   = STKSZ_TEMP,
        .bufptr  = tskstk_temp,
    };
    s_task_id = tk_cre_tsk(&ctsk);
    if (s_task_id > 0) {
        tk_sta_tsk(s_task_id, 0);
        syslog(LOG_INFO, "C1 TEMP: tempSensTask started");
    } else {
        syslog(LOG_WARN, "C1 TEMP: failed to create task");
    }
}
