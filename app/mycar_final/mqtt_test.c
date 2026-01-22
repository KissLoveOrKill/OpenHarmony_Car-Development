#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "robot_l9110s.h"
#include "ssd1306_demo.h"

#include "hi_wifi_api.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"

#include "MQTTClient.h"


static MQTTClient mq_client;

 unsigned char *onenet_mqtt_buf;
 unsigned char *onenet_mqtt_readbuf;
 int buf_size;

Network n;
MQTTPacket_connectData data = MQTTPacket_connectData_initializer;  

// 定义全局变量
int wifi_speed = 0; // 初始速度为0
int wifi_status = 4; // 0=直行, 1=后退，2=左转, 3=右转, 4=停止，5=退出
//消息回调函数
void mqtt_callback(MessageData *msg_data)
{
    size_t res_len = 0;
    uint8_t *response_buf = NULL;
    char topicname[45] = { "$crsp/" };

    LOS_ASSERT(msg_data);

    printf("topic %.*s receive a message\r\n", msg_data->topicName->lenstring.len, msg_data->topicName->lenstring.data);
    printf("message is %.*s\r\n", msg_data->message->payloadlen, msg_data->message->payload);

    // 解析主题并设置速度或动作
    if (strncmp((const char*)msg_data->topicName->lenstring.data, "speed_control", msg_data->topicName->lenstring.len) == 0) {
        // 设置速度
        int new_speed = atoi((const char*)msg_data->message->payload);
        if (new_speed > 0 && new_speed < 100) wifi_speed = new_speed;
        printf("Set speed to %d\r\n", wifi_speed);
    } else if (strncmp((const char*)msg_data->topicName->lenstring.data, "action", msg_data->topicName->lenstring.len) == 0) {
        // 支持wasd控制
        char cmd = ((char*)msg_data->message->payload)[0];
        switch(cmd) {
            case 'w': wifi_status = 0; printf("Set status to Forward\r\n"); break;
            case 's': wifi_status= 1; printf("Set status to Backward\r\n"); break;
            case 'a': wifi_status = 2; printf("Set status to Left\r\n"); break;
            case 'd': wifi_status = 3; printf("Set status to Right\r\n"); break;
            case 'x': wifi_status = 4; printf("Set status to Stop\r\n"); break;
			case 'q': wifi_status = 5; printf("Set status to Quit\r\n"); break;
            default:
                // 兼容数字指令
                {
                    int new_status = atoi((const char*)msg_data->message->payload);
                    if (new_status >= 0 && new_status <= 4) wifi_status = new_status;
                    printf("Set status to %d\r\n", wifi_status);
                }
                break;
        }
    }
}

int mqtt_connect(void)
{
	int rc = 0;
	NetworkInit(&n);
	NetworkConnect(&n, "172.20.10.10", 1883);

    buf_size  = 4096+1024;
    onenet_mqtt_buf = (unsigned char *) malloc(buf_size);
    onenet_mqtt_readbuf = (unsigned char *) malloc(buf_size);
    if (!(onenet_mqtt_buf && onenet_mqtt_readbuf))
    {
        printf("No memory for MQTT client buffer!");
        return -2;
    }

	MQTTClientInit(&mq_client, &n, 1000, onenet_mqtt_buf, buf_size, onenet_mqtt_readbuf, buf_size);
	
    MQTTStartTask(&mq_client);


    data.keepAliveInterval = 30;
    data.cleansession = 1;
	data.clientID.cstring = "ohos_hi3861";
	data.username.cstring = "melody";
	data.password.cstring = "wang686868";
	data.cleansession = 1;
	
    mq_client.defaultMessageHandler = mqtt_callback;

	//连接服务器
	rc = MQTTConnect(&mq_client, &data);

	//订阅消息，并设置回调函数
	MQTTSubscribe(&mq_client, "action", 0, mqtt_callback);
	MQTTSubscribe(&mq_client, "speed_control", 0, mqtt_callback);

	while(1)
	{	
		
		// 更新显示数据
        UpdateDisplayData(wifi_speed, wifi_status);
		MQTTMessage message;
		char payload[50];
		char nowstatus[20];
		// 根据状态设置当前状态字符串
		switch(wifi_status) {
			case 0: snprintf(nowstatus, sizeof(nowstatus), "Forward"); break;
			case 1: snprintf(nowstatus, sizeof(nowstatus), "Backward"); break;
			case 2: snprintf(nowstatus, sizeof(nowstatus), "Left"); break;
			case 3: snprintf(nowstatus, sizeof(nowstatus), "Right"); break;
			case 4: snprintf(nowstatus, sizeof(nowstatus), "Stop"); break;
			case 5: snprintf(nowstatus, sizeof(nowstatus), "Quit"); break;
			default: snprintf(nowstatus, sizeof(nowstatus), "Unknown"); break;
		}
		// 构建包含速度和状态的消息
		snprintf(payload, sizeof(payload), "{\"speed\":%d,\"status\":\"%s\"}", wifi_speed, nowstatus);
		
		message.qos = QOS1;
		message.retained = 0;
		message.payload = payload;
		message.payloadlen = strlen(payload);

		//发送消息
		if (MQTTPublish(&mq_client, "condition", &message) < 0)
		{
			printf("MQTTPublish faild !\r\n");
		}

		if(wifi_status == 0) {
			car_forward(wifi_speed);
		} else if(wifi_status == 1) {
			car_backward(wifi_speed);
		} else if(wifi_status == 2) {
			car_left(wifi_speed* 0.6); // 左转时降低速度
		} else if(wifi_status == 3) {
			car_right(wifi_speed* 0.6); // 右转时降低速度
		} else if(wifi_status == 4) {
			car_stop();
		}
		else if(wifi_status == 5) {
			printf("Exiting MQTT control...\r\n");
			car_stop();
			break; // 退出循环
		}
		usleep(1000000);
	}

	return 0;
}


void mqtt_test(void)
{
    mqtt_connect();
}


