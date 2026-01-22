#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_device.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"

#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "hi_io.h"

#include "iot_gpio.h"
#include "iot_pwm.h"
#include "iot_i2c.h"
#include "iot_errno.h"
// 全局变量：标记连接是否成功
static int g_connected = 0;
// 要连接的手机热点信息（需替换为你实际的热点名称和密码）
#define TARGET_SSID     "37220232203754"
#define TARGET_PASSWORD "12345678"

// 输出连接信息
static void PrintLinkedInfo(WifiLinkedInfo *info)
{
    if (!info) return;

    static char macAddress[32] = {0};
    unsigned char *mac = info->bssid;
    snprintf(macAddress, sizeof(macAddress), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    printf("bssid: %s, rssi: %d, connState: %d, reason: %d, ssid: %s\r\n",
           macAddress, info->rssi, info->connState, info->disconnectedReason, info->ssid);
}

// 连接状态变化回调函数
static void OnWifiConnectionChanged(int state, WifiLinkedInfo *info)
{
    if (!info) return;

    printf("%s %d, state=%d, info=\r\n", __FUNCTION__, __LINE__, state);
    PrintLinkedInfo(info);

    if (state == WIFI_SUCCESS) {
        g_connected = 1;
        printf("连接状态：已连接到 Wi-Fi，名称：%s\n", info->ssid);
    } else {
        g_connected = 0;
        printf("连接状态：连接失败或断开，原因：%d\n", info->disconnectedReason);
    }
}

// 扫描状态变化回调函数（本需求暂未重点用到，可保留基础日志）
static void OnWifiScanStateChanged(int state, int size)
{
    printf("%s %d, state = %X, size = %d\r\n", __FUNCTION__, __LINE__, state, size);
}

// 主线程函数：实现 Wi-Fi 连接流程
static void WifiConnectTask(void *arg)
{
    (void)arg;
    WifiErrorCode errCode;
    WifiEvent eventListener = {0};

    (void) arg;
    IoTGpioInit(HI_IO_NAME_GPIO_13);
    IoTGpioInit(HI_IO_NAME_GPIO_14);

    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);
    
    IoTI2cInit(0, 400000);

    //WatchDogDisable();

    usleep(20*1000);
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ssd1306_UpdateScreen();
    // 注册 Wi-Fi 事件监听器
    eventListener.OnWifiConnectionChanged = OnWifiConnectionChanged;
    eventListener.OnWifiScanStateChanged = OnWifiScanStateChanged;
    errCode = RegisterWifiEvent(&eventListener);
    if (errCode != WIFI_SUCCESS) {
        printf("注册 Wi-Fi 事件失败，错误码：%d\n", errCode);
        return;
    }
    printf("注册 Wi-Fi 事件成功\n");

    // 使能 Wi-Fi 设备
    errCode = EnableWifi();
    if (errCode != WIFI_SUCCESS) {
        printf("使能 Wi-Fi 失败，错误码：%d\n", errCode);
        return;
    }
    printf("使能 Wi-Fi 成功\n");
    osDelay(100);

    // 配置要连接的热点信息
    WifiDeviceConfig apConfig = {0};
    strcpy(apConfig.ssid, TARGET_SSID);
    strcpy(apConfig.preSharedKey, TARGET_PASSWORD);
    apConfig.securityType = WIFI_SEC_TYPE_PSK; 

    // 添加热点配置
    int netId = -1;
    errCode = AddDeviceConfig(&apConfig, &netId);
    if (errCode != WIFI_SUCCESS) {
        printf("添加热点配置失败，错误码：%d\n", errCode);
        return;
    }
    printf("添加热点配置成功，netId: %d\n", netId);

    // 连接热点
    g_connected = 0;
    errCode = ConnectTo(netId);
    if (errCode != WIFI_SUCCESS) {
        printf("发起连接失败，错误码：%d\n", errCode);
        return;
    }
    printf("正在尝试连接热点...\n");

    // 等待连接完成
    while (!g_connected) {
        osDelay(100);
        ssd1306_Init();
        ssd1306_Fill(Black);
        ssd1306_DrawString("No Connected!", Font_7x10, White);
        ssd1306_UpdateScreen();
    }

    // 连接成功后，获取并打印 IP 地址（可选）
    struct netif *iface = netifapi_netif_find("wlan0");
    if (iface) {
        err_t ret = netifapi_dhcp_start(iface);
        printf("netifapi_dhcp_start: %d\n", ret);
        osDelay(2000); 
        printf("IP 地址：%s\n", ip4addr_ntoa(&iface->ip_addr));
        ssd1306_Init();
        ssd1306_Fill(Black);
        ssd1306_DrawString("Connected:37220232203754", Font_7x10, White);
        ssd1306_UpdateScreen();
    }

    // 模拟保持连接一段时间
    osDelay(10000); 

    
}

// 入口函数：创建 Wi-Fi 连接线程
static void WifiConnectDemo(void)
{
    osThreadAttr_t attr;
    attr.name = "WifiConnectTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 10240;
    attr.priority = osPriorityNormal;

    if (osThreadNew(WifiConnectTask, NULL, &attr) == NULL) {
        printf("[WifiConnectDemo] Failed to create WifiConnectTask!\n");
    }
}

// 注册并启动入口函数
APP_FEATURE_INIT(WifiConnectDemo);