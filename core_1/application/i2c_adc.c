#include <trykernel.h>
#include "i2c_adc.h"
#include "nau7802.h"
#include "my_stdemb.h"
#include "hyb_public.h"
#include "main_c1.h"



#define FLGPTN_ADC_DRDY 0x00000001




/* -------------------------------------------------------------------------
            構造体定義
    ----------------------------------------------------------------------*/
/*デバイスコントロールブロック*/
typedef struct {
    ID      flgid;          // イベントフラグID
    ID      devid;          // デバイスID
    UW      data;           // リードした最新データ
} T_ADC_DCB;    
static T_ADC_DCB adc_devcb;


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
static void adcInit(void);
static void tsk_adc(INT stacd, void *exinf);
/* -------------------------------------------------------------------------
            ＯＳ定義
    ----------------------------------------------------------------------*/

ID  tskid_adc;                          // タスクID番号
#define STKSZ_ADC   1024                // スタックサイズ
UW  tskstk_adc[STKSZ_ADC/sizeof(UW)];   // スタック領域

/* ADC制御タスク生成情報 */
T_CTSK ctsk_adc = {
    .tskatr     = TA_HLNG | TA_RNG3 | TA_USERBUF,
    .task       = tsk_adc,
    .stksz      = STKSZ_ADC,
    .itskpri    = 2,
    .bufptr     = tskstk_adc,
};




/* ======================================================================
		ADC コントロールブロック　アクセス関数
   ====================================================================== */
ID getAdcFlgID(void)
{
    return adc_devcb.flgid;
}

ID getAdcDevID(void)
{
    return adc_devcb.devid;
}




/* ======================================================================
		ADC　タスク起動
   ====================================================================== */
void initAdcTask(void)
{
    tskid_adc = tk_cre_tsk(&ctsk_adc);
    tk_sta_tsk(tskid_adc, 0);
}




/* ======================================================================
		DRDY割り込みユーザ関数
        フラグをセットして、タスクを実行可能状態にする
   ====================================================================== */
void adcDataRdy(void)
{
    tk_set_flg(getAdcFlgID(), FLGPTN_ADC_DRDY);
}


/* ======================================================================
		i2cADCへの設定送信
        W  adr    ADCのスレーブアドレス
        UB mode 　送信種別コマンドか文字か　
        UB data　 送信データ
   ====================================================================== */
void i2cAdcTransmit(W adr, UB mode,UB data)
{
    UB cmd[2];
    SZ asz;
    ER err;

    cmd[0] = mode;
    cmd[1] = data;
    err = tk_swri_dev(getAdcDevID(), adr, cmd, sizeof(cmd), &asz);

}

/* ======================================================================
		i2cADCからレジスタ情報を取得
        W  adr      ADCのスレーブアドレス
        UB reg 　   取得したいレジスタのアドレス　
        UB rcv_buf  戻り値で取得したレジスタの設定
   ====================================================================== */
UB hal_i2c_read_reg(W adr,UB reg)
{
    UB data;
    SZ asz;
    ER err;
    UB snd_buf[1],rcv_buf[1];

    snd_buf[0] = reg;
    err = tk_swri_dev(getAdcDevID(), adr, snd_buf, sizeof(snd_buf), &asz);

    err = tk_srea_dev(getAdcDevID(), adr, rcv_buf, sizeof(rcv_buf), &asz);

    return rcv_buf[0];

}


/* ======================================================================
		ADC用デバイスドライバ呼び出し
   ====================================================================== */
static void adcInit(void)
{

    ID dd;  /*デバイスディスクリプタ*/
    UB reg=0x00;

    /* ペリフェラル初期化*/
    dd = tk_opn_dev((UB*)"i2c_adc", TD_UPDATE);
    adc_devcb.devid = dd;
    tk_dly_tsk(10);

    adcNau7802Init();

}  

/* ======================================================================
		ADCタスク　メインルーチン
   ====================================================================== */
static void tsk_adc(INT stacd, void *exinf)
{

    /* イベントフラグ */
    T_CFLG  cflg = {
        .flgatr     = TA_TFIFO | TA_WMUL,
        .iflgptn    = 0,
    };
    UINT    flgptn;
    ER  err;
    UW  rdata;
    UB rtcd;

    /* DRDY割り込みからのイベントフラグ生成 */
    err = tk_cre_flg(&cflg);

    if(err < E_OK){
        syslog(LOG_INFO,"adc_flag err");
    }
    else{
        syslog(LOG_INFO,"ADC TASK START! %d",err);
        adc_devcb.flgid = err;
    }
    
    /*ADC初期設定*/
    adcInit();

    tk_dly_tsk(10);

    /*ここよりIRQ許可*/
    irqIntInit();

    /* ADC変換開始 */
    adcNau7802StartConversion();

    tk_dly_tsk(100);

    /*AD情報初期化*/
    
    /*フラッシュデータ読み出し*/
	err = setInitZeroSpandata();  

    /*ダミーリード*/
    rdata = getNau7802ConvData();

    while(1) {

        // 変換完了待ち
        tk_wai_flg(getAdcFlgID(), FLGPTN_ADC_DRDY, TWF_ANDW | TWF_BITCLR, &flgptn, TMO_FEVR); 

        /*ADCからデータを取得*/
        rdata = getNau7802ConvData();
                
        /*データ加工*/
        //rtcd = processingData();

        /*LCDタスクへ表示依頼*/
        if(rtcd){
            if( !(get_core1_req() & EVENT_DISP_DATA) ){
                set_core1_req(EVENT_DISP_DATA);
            }
        }  

        /*次の割り込み許可*/
        //EnableInt(IRQ_BANK0, 2);

    }
    tk_slp_tsk(TMO_FEVR);   /*ここは実行されない*/
}




