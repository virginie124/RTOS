#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <stdbool.h>
#include "esp_attr.h"
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"

/* FreeRTOS.org includes. */
#include "freertos/FreeRTOSConfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"

#include "my_helper_fct.h"

static const char* TAG = "MsgQ_MAIN";

// Push button for interrupt
static const gpio_num_t PIN_PUSH_BUTTON = 15;

// Led
static const gpio_num_t PIN_LED = 2;

/* Stack size for all tasks */
const uint32_t TASK_STACK_SIZE = 4096;

/* The task functions and interrupt */
void vCounterTask(void *pvParameters);
static void Push_button_isr_handler(void *args);

/* Message Queue declaration : xMsgQ */
QueueHandle_t xMsgQ = NULL;

/* Count ISR interrupt global variable */ 
volatile uint32_t isrCount = 0;

void app_main(void) {

	// Config GPIO for Button
	gpio_config_t config_in = {0};
	config_in.intr_type = GPIO_INTR_NEGEDGE;	// falling edge interrupt
	config_in.mode = GPIO_MODE_INPUT;			// Input mode (push button)
	config_in.pull_down_en = false;
	config_in.pull_up_en = true;						// Pull-up resistor
	config_in.pin_bit_mask = (1ULL<<PIN_PUSH_BUTTON);	// Pin number
	ESP_ERROR_CHECK(gpio_config(&config_in));

	// Config GPIO for LED
	gpio_config_t config_out = {0};
	config_out.intr_type = GPIO_INTR_DISABLE;
	config_out.mode = GPIO_MODE_OUTPUT;
	config_out.pull_down_en = GPIO_PULLDOWN_DISABLE;
	config_out.pull_up_en = GPIO_PULLUP_DISABLE;
	config_out.pin_bit_mask = (1ULL<<PIN_LED);
	ESP_ERROR_CHECK(gpio_config(&config_out));
	ESP_ERROR_CHECK(gpio_set_level(PIN_LED, 0)); // 初始熄灭

	/* Create Message Queue : xMsgQ */
	// 最多存放5条消息；每条消息保存一个GPIO引脚编号
	xMsgQ = xQueueCreate(5, sizeof(gpio_num_t));
	if (xMsgQ == NULL) {
		DISPLAYEC(TAG, COLOR_RED, "MsgQ cannot be created.");
		return;
	}

	/* Create task, priority 2 : vCounterTask*/
	// 按当前模板的注释使用优先级2，任务固定在Core 0
	if (xTaskCreatePinnedToCore(vCounterTask, "CounterTask",
			TASK_STACK_SIZE, NULL, 2, NULL, 0) != pdPASS) {
		DISPLAYEC(TAG, COLOR_RED, "CounterTask cannot be created.");
		return;
	}

	/* Install ISR */
	ESP_ERROR_CHECK(gpio_install_isr_service(0));
	ESP_ERROR_CHECK(gpio_isr_handler_add(
		PIN_PUSH_BUTTON,
		Push_button_isr_handler,
		(void *)(uintptr_t)PIN_PUSH_BUTTON
	));

	/* to ensure its exit is clean */
	vTaskDelete(NULL);
}

void vCounterTask(void *pvParameters) {
	uint32_t uxCount = 0;
	gpio_num_t pinButtonNumber;
	for (;; ) {

		// Wait for queue message (xMsgQ) with timout 5 sec. otherwise DISPLAY a message to push it

    	if (xQueueReceive(xMsgQ, &pinButtonNumber,
			pdMS_TO_TICKS(5000)) == pdPASS) {

			// Increment counter
			uxCount++;
    		
			// DISPLAYC macro (COLOR_PURPLE) "Button pushed" and the isrCount variable
			DISPLAYC(COLOR_PURPLE, "Button pushed, isrCount = %lu",
				(unsigned long)isrCount);

			// Get the number of items (messages) in the queue
			UBaseType_t messagesWaiting = uxQueueMessagesWaiting(xMsgQ);

			// DISPLAYC macro (COLOR_RED) number of items (messages) IF greater than 1
			if (messagesWaiting > 1) {
				DISPLAYC(COLOR_RED, "number of items = %lu",
					(unsigned long)messagesWaiting);
			}

			// Waiting for push button signal is 1 again (test every 20 ms using vTaskDelay)
			// 按住时为0；每20 ms检查一次，直到松开变为1
			while (gpio_get_level(pinButtonNumber) == 0) {
				vTaskDelay(pdMS_TO_TICKS(20));
			}

			// DISPLAY (COLOR_PURPLE) "Button released"
			DISPLAYC(COLOR_PURPLE, "Button released");

			// Turn on/off the LED
			gpio_set_level(PIN_LED, (uxCount % 2));

			// Waiting for push button signal is 0 again (test every 20 ms using vTaskDelay)
			// 按模板要求等待下一次按下；这一段自身没有5秒超时
			while (gpio_get_level(pinButtonNumber) == 1) {
				vTaskDelay(pdMS_TO_TICKS(20));
			}
		}
		else {
			// Time out
			DISPLAYC(COLOR_YELLOW, "Please, push the button!");
		}
		
	}
}


static void IRAM_ATTR Push_button_isr_handler(void *args) {

	// Get the pin number of the push button from the argument
    gpio_num_t pinButtonNumber = (gpio_num_t)(uintptr_t)args;
    
	// Increment isrCount (global variable)
	isrCount++;

	// Send message from ISR to the queue (arg: pinButtonNumber)
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	// ISR不能等待空位：若队列已满，这次消息发送失败并被丢弃
	(void)xQueueSendFromISR(xMsgQ, &pinButtonNumber,
		&xHigherPriorityTaskWoken);

	// 如唤醒了比被中断任务优先级更高的任务，请求在中断退出时调度
	if (xHigherPriorityTaskWoken == pdTRUE) {
		portYIELD_FROM_ISR();
	}

}
