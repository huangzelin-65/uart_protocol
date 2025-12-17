#include "main.h"
#include "usart.h"
#include "uart_protocol.h"
#include <string.h>
#include <stdio.h>
#include"lcd.h"
#include "gui.h"
#include "my_delay.h"

// 状态机枚举（保留）
typedef enum{
    STATE_RECEIVE_WAIT,
    STATE_RECEIVE_DATA
}UART2_STATE;

// 统一缓冲区长度
#define UART2_BUF_SIZE 20
volatile uint16_t last_dma_len = 0;

// 全局变量：修正拼写错误，优化变量命名
volatile UART2_STATE uart2_state;
volatile uint8_t uart_type;  // 存储type字节
volatile uint8_t uart_id;           // 存储ID字节
volatile uint8_t task_id ;			//存储对应的任务ID
uint8_t rx_package[UART2_BUF_SIZE]; // DMA接收缓冲区
volatile uint8_t data_index;        // 解析数据索引（0/1/2）
volatile uint8_t rx_finish_flag;    // 解析完成标志（仅当接收2字节+帧尾时置1）
volatile uint8_t get_task_flag;     // 识别到type=0x00时置1，处理确认/取消指令
volatile uint8_t get_confirm_flag;  // 修正拼写错误：get_fonfirm_flag → get_confirm_flag
volatile uint8_t start_task_flag;		//只有当收到确认指令时置1
uint8_t lcd_displaybuf[60] = {0};
uint8_t lcd_roombuf[60] ={0};
uint8_t confirm_broadcast[4] = {0xA5,0x01,0x02,0xFB} ;
uint8_t cancel_broadcast[4] = {0xA5,0x01,0x03,0xFB} ;
uint8_t finish_task_broadcast[4] ={0xA5,0x03,0x10,0xFB} ;

// 初始化函数
void uart2_protocol_Init(void)
{
    // 初始化所有状态变量（放在最前面，规范）
    uart2_state = STATE_RECEIVE_WAIT;
    uart_type = 0;
    uart_id = 0;
    data_index = 0;
    rx_finish_flag = 0;
    get_task_flag = 0;
    get_confirm_flag = 0;
    start_task_flag = 0 ;
    task_id = 0 ;
    memset(rx_package, 0, sizeof(rx_package));

    // 初始化DMA变量
    last_dma_len = 0;

    // 启动DMA循环接收（处理返回值）
    HAL_StatusTypeDef dma_status = HAL_UART_Receive_DMA(&huart2, rx_package, UART2_BUF_SIZE);
    if (dma_status != HAL_OK)
    {
        while(1); // 错误处理
    }
}

// 解析函数：优化逻辑，添加越界保护，修正分支判断
void uart_data_parse(uint8_t rx_byte)
{
    switch(uart2_state)
    {
        case STATE_RECEIVE_WAIT:
            // 检测帧头，重置所有计数和标志
            if(rx_byte == frame_start)
            {
                data_index = 0;
                rx_finish_flag = 0;
                uart2_state = STATE_RECEIVE_DATA;
            }
            break;

        case STATE_RECEIVE_DATA:
            // 第一步：检测帧尾（优先级最高）
            if(rx_byte == frame_end)
            {
                // 仅当接收2字节后，才置解析完成标志
                rx_finish_flag = (data_index == 2) ? 1 : 0;
                uart2_state = STATE_RECEIVE_WAIT;
                data_index = 0; // 修正：重置索引，避免下一次接收异常
                break; // 跳出，不再处理后续逻辑
            }

            // 第二步：判断是否超过2字节，超出则忽略
            if(data_index >= 2)
            {
                break; // 多余字节直接忽略，不处理
            }

            // 第三步：处理任务指令和确认/取消指令
            if(get_task_flag == 1)
            {
                // 处理确认/取消指令的type和ID
                if(data_index == 0)
                {
                    uart_type = rx_byte;
                    data_index++;
                }
                else if(data_index == 1)
                {
                    uart_id = rx_byte;
                    data_index++;
                    get_task_flag = 0; // 重置任务标志
                    get_confirm_flag = 1; // 置确认标志
                }
            }
            else // get_task_flag == 0，处理普通指令
            {
                if(data_index == 0)
                {
                    uart_type = rx_byte;
                    data_index++;
                }
                else if(data_index == 1)
                {
                    task_id = rx_byte ;		//将对应的任务存起来
                    data_index++;
                }
            }
            break;

        // 默认异常处理：重置所有状态
        default:
            uart2_state = STATE_RECEIVE_WAIT;
            data_index = 0;
            get_task_flag = 0;
            get_confirm_flag = 0;
            break;
    }
}

// 任务函数：优化逻辑，匹配确认指令的处理
void task_set(uint8_t confirm_type, uint8_t confirm_id)
{

    if(confirm_type == 0x01 && confirm_id == 0x00)
    {
        uint8_t send_data[2] = {uart_type, uart_id};
        HAL_UART_Transmit(&huart1, send_data, 2, 100);
        HAL_UART_Transmit(&huart2, confirm_broadcast, 4, 100);	//成功播报
        start_task_flag = 1 ;
    }
    // 可选：处理取消指令（比如0x02/0x00时不发送，仅重置）
    else if(confirm_type == 0x01 && confirm_id == 0x01)
    {
        // 取消指令：清空数据，不发送
        HAL_UART_Transmit(&huart2, cancel_broadcast, 4, 100);
        LCD_Clear(0x0000);
        GUI_sprintf_string(20, 20, (uint8_t*)"Delivery Cancel", 20, 1, 0x0000, 0x001f);	//LCD显示取消
        uart_type = 0;
        uart_id = 0;
    }

    // 重置所有变量，准备下一次解析
    uart_type = 0;
    uart_id = 0;
    data_index = 0;
    rx_finish_flag = 0;
    get_confirm_flag = 0; // 重置确认标志
}

// 设置任务标志函数：仅当type=0x00时置位
void set_get_task_flag(uint8_t task_type)
{
    if(task_type == 0x00)
    {
        get_task_flag = 1;
    }
    else return ;
}
void task_moni(uint8_t rx_task_id)
{
	uint8_t room_num = 0 ;
	switch(rx_task_id){
	case 0x04:
		room_num= 1 ;
		break ;
	case 0x05:
		room_num= 2 ;
		break ;
	case 0x06:
		room_num= 3 ;
		break ;
	case 0x07:
		room_num= 4 ;
		break ;
	}
	LCD_Clear(0x0000);
	sprintf((char*)lcd_displaybuf,"Box delivery to");
	GUI_sprintf_string(0, 0, lcd_displaybuf, strlen((char*)lcd_displaybuf), 1, 0xf800, 0x001f);
	sprintf((char*)lcd_roombuf,"Room %d",room_num);
	GUI_sprintf_string(20, 20, (uint8_t*)lcd_roombuf,strlen((char*)lcd_roombuf), 1, 0xf800, 0x001f);
	my_delay_ms(300);
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
	my_delay_ms(300);
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
	my_delay_ms(300);
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
	my_delay_ms(300);
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
	my_delay_ms(300);
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
	my_delay_ms(300);
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
	my_delay_ms(300);
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
	my_delay_ms(300);
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_8);
	LCD_Clear(0x0000);
	HAL_UART_Transmit(&huart2, finish_task_broadcast, 4, 100);
	GUI_sprintf_string(20, 20, (uint8_t*)"Delivery Finished", 20, 1, 0x0000, 0x001f);

}
