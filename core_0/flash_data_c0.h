#ifndef FLASH_DATA_C0_H
#define FLASH_DATA_C0_H

#define BCC_ORG			(0x5a5a5a5a)

#define DWORD  (4)

// W25Q16JVの最終ブロック(Block31)のセクタ0の先頭アドレス = 0x1F0000
const uint32_t FLASH_TARGET_OFFSET = 0x1F0000;

/*データは固定で4byte。データ数63個。最後はBCC。合計256byte*/
typedef enum 
{
	SPANCOEF = 0,	/*スパン係数*/
	REAL_ZERO,		/*真ゼロ*/
	TEMP_ZERO,		/*仮ゼロ*/	
	CRC_CALC = 63,	/*CRC*/
	
} E2_DATA;


UW getDummyFunc(void);
void setDummyFunc(UW data);


#endif /* FLASH_DATA_C0_H */

