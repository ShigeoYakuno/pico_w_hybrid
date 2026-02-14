#include <trykernel.h>
#include "i2c_adc.h"
#include "nau7802.h"
#include "my_stdemb.h"




/* -------------------------------------------------------------------------
            構造体定義
    ----------------------------------------------------------------------*/

typedef struct {
    UB      pu_ctrl;    // PU_CTRLレジスタの値
    UB      ctrl_1;     // CTRL1レジスタの値
    UB      ctrl_2;     // CTRL2レジスタの値
    UB      otp_b1;
    UB      pga_pwr;
} NAU7802_CB;    
static NAU7802_CB reg_nau7802;

/* -------------------------------------------------------------------------
            内部変数定義
    ----------------------------------------------------------------------*/

/* -------------------------------------------------------------------------
            外部変数定義
    ----------------------------------------------------------------------*/	
/* -------------------------------------------------------------------------
            外部変数参照
    ----------------------------------------------------------------------*/
/* -------------------------------------------------------------------------
            プロトタイプ宣言
    ----------------------------------------------------------------------*/
/* -------------------------------------------------------------------------
            プロトタイプ宣言(内部)
    ----------------------------------------------------------------------*/
static void nau7802Calibration(void);

/* -------------------------------------------------------------------------
            ＯＳ定義
    ----------------------------------------------------------------------*/



/* ======================================================================
		NAU7802　レジスタ設定値参照
   ====================================================================== */
UB getreg_pu_ctrl( void)
{
    return reg_nau7802.pu_ctrl;
}

UB getreg_ctrl1( void)
{
    return reg_nau7802.ctrl_1;
}

UB getreg_ctrl2( void)
{
    return reg_nau7802.ctrl_2;
}

UB getreg_otp_b1( void)
{
    return reg_nau7802.otp_b1;
}

UB getreg_pga_pwr( void)
{
    return reg_nau7802.pga_pwr;
}

/* ======================================================================
		NAU7802　バーストリードモードにてAD値を取得
   ====================================================================== */
UW getNau7802ConvData(void)
{
    UB rdata[3];
    UW result;
    SZ asz;
    ER err;
    UB snd_buf[1];

    snd_buf[0] = ADCO_B2_ADDR;

    err = tk_swri_dev(getAdcDevID(), NAU7802_ADR, snd_buf, sizeof(snd_buf), &asz);

    err = tk_srea_dev(getAdcDevID(), NAU7802_ADR, rdata, sizeof(rdata), &asz);

    result = ((rdata[0] << 16) | (rdata[1] << 8) | rdata[2]);

    return result;
}


/* ======================================================================
		NAU7802用　AD変換開始
   ====================================================================== */
void adcNau7802StartConversion(void)
{
    UB reg = 0;
    /* Start conversion */
    reg = hal_i2c_read_reg(NAU7802_ADR,PU_CTRL_ADDR);
    reg |= CS_START_CONVERSION; /* CS=1 */
    i2cAdcTransmit(NAU7802_ADR,PU_CTRL_ADDR, reg);
}

/* ======================================================================
		NAU7802用　キャリブレーション
   ====================================================================== */
static void nau7802Calibration(void)
{
    UB reg = 0x00;

    reg = hal_i2c_read_reg(NAU7802_ADR,CTRL2_ADDR);
    reg &= ~(CALMOD_Msk | CALS_Msk);

    /* Set Calibration mode */
    reg |= CALMOD_OFFSET_INTERNAL;   /* Calibration mode = Internal Offset Calibration */

    /* Start calibration */
    reg |= CALS_ACTION;              /* Start calibration */
    i2cAdcTransmit(NAU7802_ADR,CTRL2_ADDR, reg);

    tk_dly_tsk(100); /* Wait 100ms */

    reg = hal_i2c_read_reg(NAU7802_ADR, CTRL2_ADDR);

    if ((reg & CAL_ERR_Msk) != 0){
        syslog(LOG_INFO,"adc_calibration err");    /* error */
    }
    reg_nau7802.ctrl_2 = reg;   

}



/* ======================================================================
		NAU7802用　ペリフェラル初期設定
   ====================================================================== */
void adcNau7802Init(void)
{

    UB reg=0x00;

    /* PUレジスタ　リセット RRビットを1にして、また0に戻す*/
    reg = reg | RR_RESET;
    i2cAdcTransmit(NAU7802_ADR,PU_CTRL_ADDR , reg);
	tk_dly_tsk(10);

    reg =  RR_NORMAL;         /* Enter Noraml mode */
    i2cAdcTransmit(NAU7802_ADR,PU_CTRL_ADDR , reg);
    reg_nau7802.pu_ctrl = reg;  /*レジスタの値を退避*/
    tk_dly_tsk(10);


    /* CTRL1　LDO,GAIN設定 */
    reg = 0x00;
    reg = (CRP_ACTIVE_LOW |             /* DRDY = LOW Active */
           DRDY_SEL_OUTPUT_CONVERSION | /* DRDY output = conversion ready */
           VLDO_3V3 |                   /* LDO = 3.3V */
           GAINS_64);                    /* PGA = x64 */

    i2cAdcTransmit(NAU7802_ADR,CTRL1_ADDR , reg);
    reg_nau7802.ctrl_1 = reg;
    tk_dly_tsk(10);

    
    /* CTRL2　サンプリングレート設定 */
    reg = 0x00;
    reg = ( CHS_CH1 |   /* Input channel = CH1 */
            CRS_320);    /* Sample rate */
    i2cAdcTransmit(NAU7802_ADR,CTRL2_ADDR, reg);
    reg_nau7802.ctrl_2 = reg;
    tk_dly_tsk(10);


    /* B1レジスタ　Turn off CLK_CHP. From 9.1 power on sequencing*/
    reg = 0x30;
    i2cAdcTransmit(NAU7802_ADR,OTP_B1_ADDR, reg);
    reg_nau7802.otp_b1 = reg;
    tk_dly_tsk(10);

    /* PGAレジスタ　バッファ有効*/
    reg = 0x00;
    reg = PGA_OUTPUT_BUFFER_ENABLE;
    i2cAdcTransmit(NAU7802_ADR,PGA_PWR_ADDR, reg);
    reg_nau7802.pga_pwr = reg;
    tk_dly_tsk(10);

    /* PUレジスタ　Power on */
    reg = getreg_pu_ctrl() | PUA_POWER_UP;  /* Power on analog circuits */
    i2cAdcTransmit(NAU7802_ADR,PU_CTRL_ADDR, reg);
    tk_dly_tsk(10);

    reg |= PUD_POWER_UP; /* Power on digital circuits */
    i2cAdcTransmit(NAU7802_ADR,PU_CTRL_ADDR, reg);
    reg_nau7802.pu_ctrl = reg;
    tk_dly_tsk(10);

    /* Calibration */
    nau7802Calibration();
}


