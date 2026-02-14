#include <stdio.h>
#include "pico/stdlib.h"
#include <hardware/flash.h>
#include "hardware/sync.h"
#include "pico/multicore.h"
#include "../core_1/application/hyb_public.h"
#include "../core_1/application/my_stdemb.h"
#include "core_0/lcd_1602_i2c_c0.h"
#include "core_0/flash_data_c0.h"

typedef struct {
	unsigned char data;				/* 種類			*/
	unsigned long *get_func_addr;	/* 関数のアドレス	*/
	unsigned long *set_func_addr;	/* 関数のアドレス	*/
} E2_DATA_TBL;

static uint8_t flash_wr_data_buf[FLASH_PAGE_SIZE] = {0};


/* ======================================================================
			フラッシュデータテーブル    データ4byte固定で64個=256byte
   ====================================================================== */

static const E2_DATA_TBL E2memdata[] =
{
	/*種類			        取得先							参照先*/
	{ 0		            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
	{ 1	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
	{ 2	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 3	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 4	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 5	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 6	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 7	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 8	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 9	                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 10                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 11                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 12                ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 13	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 14	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 15	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 16	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 17	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 18	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 19	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 20	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 21	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 22	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 23	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 24	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 25	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 26	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 27	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 28	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 29	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 30	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 31	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 32	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 33	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 34	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 35	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 36	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 37	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 38	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 39	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 40	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 41	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 42	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 43	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 44	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 45	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 46	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 47	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 48	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 49	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 50	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 51	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 52	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 53	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 54	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 55	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 56	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 57	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 58	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 59	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 60	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 61	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
    { 62	            ,(UW *)getDummyFunc		    ,(UW *)setDummyFunc		    },
	{ CRC_CALC  	    ,(UW *)getDummyFunc			,(UW *)setDummyFunc			},/*チェックサム*/
};
   

/* ======================================================================
        フラッシュデータをRAMに展開
   ====================================================================== */
B setInitZeroSpandata(void)
{
    UW temp,ofs=0;
    UW bcc = (UW)BCC_ORG;
    UB i=0;
    void	(*func)( UW a1 );

    const UW *f_block_rd = (const UW *) (XIP_BASE + FLASH_TARGET_OFFSET);

    for(i=0;i<CRC_CALC;i++){	
        temp = f_block_rd[ofs];	/*データ読み取り*/
        func = (void (*)(UW))E2memdata[i].set_func_addr;
        func( temp );
        bcc ^= temp;
        ofs += 1;	/*4byteずつアドレスをオフセット*/
    }

    /*ブロックチェックキャラクタ確認*/
    if(bcc != f_block_rd[ofs]){
        syslog(LOG_INFO,"BCC_ERR");
        return -1;/*E_SYS*/
    }
    return 0;/*E_OK*/

}



/* ======================================================================
        設定データをフラッシュに書き込み    core1で行うこと
   ====================================================================== */
void memorySettingExec(void)
{
	
	UW temp,ofs=0;
	UW bcc = (UW)BCC_ORG;
    UB i=0;
	UW	(*func)( void );
    UW ints;

	syslog(LOG_INFO,"CMD_W");

	for(i=0;i<CRC_CALC;i++){	
		/*データ取得*/
        func= (UW (*)(void))E2memdata[i].get_func_addr;
        temp = func( );
        memcpy( &flash_wr_data_buf[ofs], &temp, DWORD);
        bcc ^= temp;
		ofs += DWORD;	/*アドレスをオフセット*/
	}


	/*最後にBCC(ブロックチェックキャラクタ)を書き込む*/
	memcpy( &flash_wr_data_buf[ofs], &bcc, DWORD);
	//ofs += E2memdata[CRC_CALC].size;

    // 割り込み無効にする
    ints = save_and_disable_interrupts();
    // コア0を停止
    multicore_lockout_start_blocking();
    // Flash消去    消去単位　FLASH_SECTOR_SIZE(4096Byte) の倍数
    flash_range_erase(FLASH_TARGET_OFFSET, FLASH_SECTOR_SIZE);

    // Flash書き込み    書込単位　FLASH_PAGE_SIZE(256Byte) の倍数
    flash_range_program(FLASH_TARGET_OFFSET, flash_wr_data_buf, FLASH_PAGE_SIZE);

    // コア0を再開
    multicore_lockout_end_blocking();
    
    // 割り込みフラグを戻す
    restore_interrupts(ints);
	
}










/* ======================================================================
        ダミー関数
   ====================================================================== */
UW getDummyFunc(void)
{
	return 0;
}
void setDummyFunc(UW data)
{
	;
}

void save_test(void)
{
    // W25Q16JVの書き込み最小単 = FLASH_PAGE_SIZE(256Byte)
    uint8_t wd[FLASH_PAGE_SIZE] ={0};

    wd[0] = 'S';
    wd[1] = 'A';
    wd[2] = 'M';
    wd[3] = 'P';
    wd[4] = 'L';
    wd[5] = 'E';

    // 割り込み無効にする
    uint32_t ints = save_and_disable_interrupts();

    // コア0を停止
    multicore_lockout_start_blocking();

    // Flash消去
    //  消去単位　FLASH_SECTOR_SIZE(4096Byte) の倍数
    flash_range_erase(FLASH_TARGET_OFFSET, FLASH_SECTOR_SIZE);
    // Flash書き込み
    //  書込単位　FLASH_PAGE_SIZE(256Byte) の倍数
    flash_range_program(FLASH_TARGET_OFFSET, wd, FLASH_PAGE_SIZE);

    // コア0を再開
    multicore_lockout_end_blocking();
    
    // 割り込みフラグを戻す
    restore_interrupts(ints);

    syslog(LOG_INFO,"write data: %s", wd);
}


void load_test(void)
{
    // XIP_BASE(0x10000000)はflash.hで定義済み
    const uint8_t *f_block_rd = (const uint8_t *) (XIP_BASE + FLASH_TARGET_OFFSET);
    uint8_t f_rd[16]={0};
    
    for(int i=0; i<8; i++){
        f_rd[i] = f_block_rd[i];
    }

    syslog(LOG_INFO,"span %x %x %x %x", f_rd[0],f_rd[1],f_rd[2],f_rd[3]);
    syslog(LOG_INFO,"zero %x %x %x %x", f_rd[4],f_rd[5],f_rd[6],f_rd[7]);
}

