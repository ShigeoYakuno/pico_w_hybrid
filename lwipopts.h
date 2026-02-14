#ifndef LWIPOPTS_H
#define LWIPOPTS_H

/* =========================================================================
 *  Pico W (RP2040 + CYW43) 用 lwIP 設定（ポーリング + ベアメタル想定）
 *  - NO_SYS = 1 : OS なし
 *  - ソケット / netconn API は使わず、RAW API を基本とする
 *  必要に応じて後でチューニングしていく前提の最小構成です。
 * ========================================================================= */

/* OS 非依存構成 --------------------------------------------------------- */
#define NO_SYS                          1
#define SYS_LIGHTWEIGHT_PROT            0

/* 使用するAPI層 --------------------------------------------------------- */
#define LWIP_RAW                        1
#define LWIP_NETCONN                    0
#define LWIP_SOCKET                     0

/* netif 関連API
 * cyw43_lwip.c から netif_set_hostname() が呼ばれるため有効化する
 */
#define LWIP_NETIF_HOSTNAME             1

/* プロトコル有効化 ------------------------------------------------------ */
#define LWIP_TCP                        1
#define LWIP_UDP                        1
#define LWIP_ICMP                       1
#define LWIP_DNS                        1
#define LWIP_DHCP                       0

/* メモリ関連 ------------------------------------------------------------ */
#define MEM_ALIGNMENT                   4
#define MEM_SIZE                        (8 * 1024)

/* pbuf / buffer 数など（暫定値。負荷が高ければ後で要調整） */
#define MEMP_NUM_PBUF                   16
#define MEMP_NUM_TCP_PCB                5
#define MEMP_NUM_UDP_PCB                5
#define PBUF_POOL_SIZE                  16

/* チェックサム（RP2040 ではソフトウェア計算） ------------------------- */
#define LWIP_CHECKSUM_CTRL_PER_NETIF    0
#define CHECKSUM_GEN_IP                 1
#define CHECKSUM_GEN_UDP                1
#define CHECKSUM_GEN_TCP                1
#define CHECKSUM_GEN_ICMP               1
#define CHECKSUM_CHECK_IP               1
#define CHECKSUM_CHECK_UDP              1
#define CHECKSUM_CHECK_TCP              1

/* デバッグは一旦すべて OFF -------------------------------------------- */
#define LWIP_DEBUG                      0

#endif /* LWIPOPTS_H */

