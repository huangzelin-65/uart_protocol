#ifndef _UART_PROTOCOL_H
#define _UART_PROTOCOL_H

#define frame_start 0XA5
#define frame_end   0XFB
#define rx_len      4

extern volatile uint8_t uart_type;
extern volatile uint8_t uart_id;
extern volatile uint16_t last_dma_len;
extern volatile uint8_t rx_finish_flag;
extern uint8_t rx_package [20] ;
extern volatile uint8_t get_task_flag ;
extern volatile uint8_t get_confirm_flag ;
extern volatile uint8_t start_task_flag;
extern volatile uint8_t task_id ;
void uart2_protocol_Init(void);
void uart_data_parse(uint8_t rx_byte) ;
void task_set(uint8_t confirm_type,uint8_t confirm_id) ;
void set_get_task_flag(uint8_t task_type) ;
void task_moni(uint8_t rx_task_id);

#endif
