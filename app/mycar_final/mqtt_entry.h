#ifndef MQTT_ENTRY_H
#define MQTT_ENTRY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lwip/netif.h"
#include "hi_wifi_api.h"

// 常量定义
#define APP_INIT_VAP_NUM    2
#define APP_INIT_USR_NUM    2

// 声明全局变量
extern int wifi_ok_flg;

// 声明函数
void hi_sta_reset_addr(struct netif *pst_lwip_netif);
void wifi_wpa_event_cb(const hi_wifi_event *hisi_event);
int hi_wifi_start_connect(void);
int hi_wifi_start_sta(void);
void wifi_sta_task(void *arg);

#ifdef __cplusplus
}
#endif

#endif // MQTT_ENTRY_H