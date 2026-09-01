#include "wifi.h"
#include "string.h"
#include "usart1.h"
#include "stdio.h"
#include "stdlib.h"
#include "bsp_lcd.h"
#include "ctype.h"
#include "car1.h"
#include "car2.h"
#include "tcp.h"
#include "motor.h"
#include "dht11.h"
#define Delay_nms Delay_ms
__MESSAGE wifimessage;


//WIFI----����5--USART
uint8_t wifi_data = 0;		//���ڽ��յ�������
uint16_t wifi_recv_count = 0;//������¼�������ݵ�����
uint16_t wifi_recv_len = 0;//�������������ɺ����ݵĳ���
uint8_t wifi_SendData_buff[WIFI_MAX_BUFF_SIZE] = {0};//���ͻ�����
uint8_t wifi_RecvData_buff[WIFI_MAX_BUFF_SIZE] = {0};//���ջ�����
int tcpflag = 0;//TCP״̬
int bpflage = 0;//����״̬
//int L9Sflage = 0;//���״̬
int myflage = 0;
int bflage = 0;
int count = 0;
int l9s = 0;
int lnum = 0;
//int perstat = 0;//��ʻ״̬
int timeflag = 1;
void Wifi_Config(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_Init(GPIOB, &GPIO_InitStructure);	
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
	
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 115200;//������
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//����Ӳ��������
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//�������ͽ�����ʹ��
	USART_InitStructure.USART_Parity = USART_Parity_No;//û����żУ��
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//1��ֹͣλ
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//8������λ
	USART_Init(USART3, &USART_InitStructure);
	
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);//��USART3��RXNE�ж�
	USART_ITConfig(USART3, USART_IT_IDLE, ENABLE);//�򿪿����ж�
	NVIC_SetPriority(USART3_IRQn, 1);
	NVIC_EnableIRQ(USART3_IRQn);
	
	USART_Cmd(USART3, ENABLE);//ʹ��USART3
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	GPIOE->ODR  |= 0x1<<6;
}

void USART3_SendByte(uint8_t data)
{
	while(USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET) 
	{}
	USART_SendData(USART3,data);	
}

void Wifi_SendBuff(uint8_t * buff, uint16_t len)
{
	for(uint32_t i=0; i<len; i++) {
		USART3_SendByte(buff[i]);
	}
}

void Wifi_SendStr(char *str)
{
	while(*str != '\0') {
		USART3_SendByte(*str++);
	}
}

//3����һ�����ȵ��ַ���
void WifiSendbuff(uint8_t *str,uint8_t lenth)
{
	for(uint8_t i=0;i<lenth;i++)
	{
		USART3_SendByte(str[i]);
	}
}
/**
 * ���ܣ������ַ������Ƿ������һ���ַ���
 * ������
 *       dest��������Ŀ���ַ���
 *       src������������
 *       retry_ms:��ѯ��ʱʱ��
 * ����ֵ�����ҽ��  �����������ַ����������ַ����е�λ��
 *						 = NULL  û���ҵ��ַ���		
 */
char * FindStr(char* dest, char* src, uint16_t retry_nms)
{
	while(retry_nms-- && strstr(dest, src) == NULL)
		Delay_nms(1);
	return strstr(dest, src);
}


//�˳�͸��
void Wifi_CloseTransmission(void)
{
	Wifi_SendStr("+++");
	Delay_nms(500);
}

//��͸��
uint8_t Wifi_OpenTransmission(void)
{
	memset(wifi_RecvData_buff, 0, WIFI_MAX_BUFF_SIZE);
	Wifi_SendStr("AT+CIPMODE=1\r\n");
	if(FindStr((char*)wifi_RecvData_buff, "OK", 1000) != NULL)
		return 1;
	return 0;
}


//Wifiģ���ʼ��		wifi�� SSID			���� PWD
uint8_t Wifi_Initialization(char * SSID, char * PWD)
{
	int wifi_stat = 0;
wifi:
	LCD_ShowStringAndHz(64,230,260,320,16,(u8*)"Wifi ������..",0);
	char init_esp_buf[128] = {0};
	Wifi_Config();//���õײ㴮��
	Wifi_CloseTransmission();
	Delay_nms(1000);
	
	memset(wifi_RecvData_buff, 0, WIFI_MAX_BUFF_SIZE);
	Wifi_SendStr("AT\r\n");
	if(FindStr((char *)wifi_RecvData_buff, "OK", 200) != NULL)
		printf("��⵽ esp8266\r\n");
	else{
		printf("û�м�⵽ esp8266\r\n");
		return 1;
	}
	Delay_nms(2000);
	
	memset(wifi_RecvData_buff, 0, WIFI_MAX_BUFF_SIZE);
	Wifi_SendStr("AT+CWMODE=1\r\n");
	if(FindStr((char *)wifi_RecvData_buff, "OK", 200) != NULL)
		printf("Station ���óɹ�\r\n");
	else{
		printf("Station ����ʧ��\r\n");
		return 2;
	}	
	Delay_nms(2000);
	
	memset(wifi_RecvData_buff, 0, WIFI_MAX_BUFF_SIZE);
	sprintf(init_esp_buf, "AT+CWJAP=\"%s\",\"%s\"\r\n ", SSID, PWD);
	Wifi_SendStr(init_esp_buf);
	Delay_nms(2000);
	
	if(FindStr((char *)wifi_RecvData_buff, "OK", 10000) != NULL)
	{
		printf("WIFI ���ӳɹ�\r\n");
		LCD_ShowStringAndHz(64,230,310,320,16,(u8*)"Wifi ���ӳɹ�",0);
	}
	else{
		printf("WIFI ����ʧ��\r\n");
		LCD_ShowStringAndHz(64,230,310,320,16,(u8*)"Wifi ����ʧ��",0);
		goto wifi;
		return 3;
	}
	Delay_ms(1000);
	wifi_stat = Wifi_ConnectServer("TCP",S_IP,S_PORT);
	if(wifi_stat==0)
	{
		tcpflag = 1;
		LCD_ShowStringAndHz(64,230,310,320,16,(u8*)"���ӷ������ɹ�",0);
	}
	else{
		LCD_ShowStringAndHz(64,230,310,320,16,(u8*)"���ӷ�����ʧ��",0);
		return 4;
	}
//	Delay_nop_nms(1000);
	return 0;
}

/**
 * ���ܣ�ʹ��ָ��Э��(TCP/UDP)���ӵ�������
 * ������
 *         mode:Э������ "TCP","UDP"
 *         ip:Ŀ�������IP
 *         port:Ŀ���Ƿ������˿ں�
 * ����ֵ��
 *         ���ӽ��,��0���ӳɹ�,0����ʧ��
 * ˵���� 
 *         ʧ�ܵ�ԭ�������¼���(UARTͨ�ź�ESP8266���������)
 *         1. Զ�̷�����IP�Ͷ˿ں�����
 *         2. δ����AP
 *         3. �������˽�ֹ����(һ�㲻�ᷢ��)
 */

uint8_t Wifi_ConnectServer(char* mode, char* ip, uint16_t port)
{
//    Wifi_CloseTransmission();//ȷ���˳�֮ǰ��͸��ģʽ���������
    
    memset(wifi_SendData_buff, 0, WIFI_MAX_BUFF_SIZE);
    memset(wifi_RecvData_buff, 0, WIFI_MAX_BUFF_SIZE);
    
    //�������ӷ�����ָ��
    sprintf((char *)wifi_SendData_buff, "AT+CIPSTART=\"%s\",\"%s\",%d\r\n", mode, ip, port);
    Wifi_SendStr((char *)wifi_SendData_buff);
    if(FindStr((char *)wifi_RecvData_buff, "CONNECT", 8000) == NULL)
    {
        return 1; //����������ʧ��
    }
    
    //����͸��ģʽ
    if(Wifi_OpenTransmission() == 0) 
    {
        return 2; //͸��ģʽ����ʧ��
    }
    
    memset(wifi_RecvData_buff, 0, WIFI_MAX_BUFF_SIZE); 
    Delay_nms(500);
    Wifi_SendStr("AT+CIPSEND\r\n");//����͸������״̬
    if(FindStr((char*)wifi_RecvData_buff, ">", 200) == NULL)
    {
        return 3; //͸������״̬�л�ʧ��
    }
    return 0; //���в���ɹ������ӽ���
}


void USART3_IRQHandler(void)
{
	uint8_t data = 0;
	if(USART_GetFlagStatus(USART3, USART_FLAG_RXNE) == SET) {
		data = USART3->DR;//��ȡRX�����յ�������
		USART1->DR = data;
//		if(data == '\0')
//			data = '0';
		wifi_RecvData_buff[wifi_recv_count++] = data;
		wifimessage.rxover=0;
		
	}
	if(USART_GetFlagStatus(USART3, USART_FLAG_IDLE) == SET) {
		data = USART3->SR;
		data = USART3->DR;
		wifi_recv_len = wifi_recv_count;
		wifi_recv_count = 0;
		wifimessage.rxover=1;
	}
	
}

/**
 * ���ܣ���ͷ����ϴ�����
 * ������
 *         mode:data��Ҫ�ϴ�������
 * ����ֵ��
 *         ��
 * ˵���� 
 *         ��
 */
void DatatoBaFa(void)
{
	u8 buff[100] = {0};
    memset(buff, 0, 100);
	if(wifimessage.is_fatigue_detected)
	{
		sprintf((char *)buff, "#1#1#1#%d#",temp1);  // ƣ��״̬��������111
	}
	else {
		sprintf((char *)buff, "#0#0#0#%d#",temp1);  // ƣ��״̬��������111
	}
	// ���Դ�ӡ��ȷ�Ϸ��͵�ԭʼ����
    printf("���͵�������ԭʼ����: %s\n", buff);
    Wifi_SendStr((char *)buff);
}


/**
 * ���ܣ����� WiFi ���ݣ����ƣ�ͼ�ʻָ��
 * ������
 *       data_buff�����յ������ݻ�����
 *       data_len�����ݳ���
 * ����ֵ����
 * ˵����
 *       1. ���� PC �˷��͵�ƣ��ָ��Ϊ "FATIGUE_ALERT"
 *       2. ��⵽ָ������� is_fatigue_detected = 1
 */

// ģ���ֻ���Ч����������+���ٽ��棩
void SimulatePhoneVibration(void)
{
    uint8_t i;
    // ѭ��8����-ͣ�٣���ʱ��Լ1.5�룩
    for(i = 0; i < 20; i++)
    {
        Motor_Start(1000);  // ��ǿ����
        Delay_ms(60);       // ��60ms���̴٣�
        Motor_Stop();       // ֹͣ��
        Delay_ms(40);       // ͣ��40ms�����ݼ����
    }
    
    // ���һ���Գ�����β����������ʵ�ֻ���
    Motor_Start(800);
    Delay_ms(100);
    Motor_Stop();
}

extern struct tm mytime;
int extractTime(const char *recvData) 
{
	printf("recvData:%s\r\n",recvData);
	int year, month, day, hour, minute,sec;
    // ���������Ч��
    if (recvData == NULL || strlen(recvData) != 15) {
        return -1; // ��ʽ����
    }
    
    // ��ȡ��ʱ���ֶ�
    char temp[5]; // ��ʱ������
    
    // ��ȡ��� (ǰ4λ)
    strncpy(temp, recvData, 4);
    temp[4] = '\0';
	year = atoi(temp);
    // ��ȡ�·� (5-6λ)
    strncpy(temp, recvData + 4, 2);
    temp[2] = '\0';
    month = atoi(temp);
    
    // ��ȡ���� (7-8λ)
    strncpy(temp, recvData + 6, 2);
    temp[2] = '\0';
    day = atoi(temp);
    
    // ��ȡСʱ (9-10λ)
    strncpy(temp, recvData + 8, 2);
    temp[2] = '\0';
    hour = atoi(temp);
    
    // ��ȡ���� (11-12λ)
    strncpy(temp, recvData + 10, 2);
    temp[2] = '\0';
    minute = atoi(temp);
    
    // ��ȡ���� (13-14λ)
    strncpy(temp, recvData + 12, 2);
    temp[2] = '\0';
    sec = atoi(temp);
	printf("%d��%d��%d��%dʱ%d��%d��\r\n",year, month, day, hour, minute,sec);
	mytime.tm_year = year-1900;
	mytime.tm_mon = month-1;
	mytime.tm_mday = day;
	mytime.tm_hour = hour;
	mytime.tm_min = minute;
	mytime.tm_sec = sec;
	Time_Adjust();
    return 0; // ��ȡ�ɹ�
}




void Wifi_Data_Parse(void)
{
	
    // ��������ɱ�־λ
    if(wifimessage.rxover == 1)
    {
        // 1. �����־λ�������ظ�����ͬһ�����ݣ�
        wifimessage.rxover = 0;
//        printf("DATA:%s\r\n",wifi_RecvData_buff);
        // 2. ��ȫ�������ݣ���ֹԽ�磩
        char recv_str[WIFI_MAX_BUFF_SIZE + 1] = {0};
        // ���ƿ������ȣ����⻺�������
        uint16_t copy_len = (wifi_recv_len > WIFI_MAX_BUFF_SIZE) ? WIFI_MAX_BUFF_SIZE : wifi_recv_len;
        strncpy(recv_str, (char *)wifi_RecvData_buff, copy_len);
        recv_str[copy_len] = '\0';  // �ֶ������ַ���������
        
        // 3. ���Դ�ӡ���鿴ʵ���յ������ݣ��ؼ�����
        printf("ԭʼ��������: %s (����: %d)\r\n", recv_str, wifi_recv_len);
		if(timeflag == 1)
		{
			timeflag = 0;
			extractTime(recv_str);
		}	
        // 4. ƥ����ȷ��ָ���PC�˷��͵��ַ�����ȫһ�£�
        if(strstr(recv_str, "FATIGUE_ALERT") != NULL) 
        {
			wifimessage.is_fatigue_detected = 1;
			if(myflage==0)
			{
				
				LCD_ShowPicture(20,30,200,200,(uint8_t *)gImage_car1);	//��ʾͼƬ
				LCD_ShowStringAndHz(80,30,128,16,16,(u8 *)"��ʻ״̬:",0);
				LCD_ShowStringAndHz(150,30,128,16,16,(u8 *)"ƣ�ͼ�ʻ",0);
				printf("�յ�ƣ�ͼ�ʻָ�\n");
				myflage = 1;
				bpflage = 1;
//				perstat = 1;
				Play_42(66,1);  // �����Ǳ�������
				while(count!=10)
				{
					count++;
					bflage=!bflage;
					if(bflage)
					{
						BEEP_ON;
					}
					else{
						BEEP_OFF;
					}
					Delay_ms(80);
				}
				
				SimulatePhoneVibration();
			count = 0;
				
			}
			if(bflage)
			{
				BEEP_OFF;
			}
        } 
        else 
        {
			myflage = 0;
			bpflage = 0;
//			perstat = 0;
			LCD_ShowPicture(20,30,200,200,(uint8_t *)gImage_car2);	//��ʾͼƬ
			LCD_ShowStringAndHz(80,30,128,16,16,(u8 *)"��ʻ״̬:",0);
			LCD_ShowStringAndHz(150,30,128,16,16,(u8 *)"������ʻ",0);
            wifimessage.is_fatigue_detected = 0;
        }
        if(strstr(recv_str, "SERVER_DOWN")!= NULL)
		{
			LCD_Clear(WHITE);
			LCD_ShowPicture(10,10,230,200,(uint8_t *)gImage_tcp);	//��ʾͼƬ
			LCD_ShowStringAndHz(70,220,230,16,16,(u8 *)"�������쳣",0);
//			timeflag = 1;
		}
        // 5. ��ս��ջ�������׼���´ν��գ�
        memset(wifi_RecvData_buff, 0, WIFI_MAX_BUFF_SIZE);
        wifi_recv_len = 0;
    }
	printf("Wifi_Data_Parse.................\r\n");
}

