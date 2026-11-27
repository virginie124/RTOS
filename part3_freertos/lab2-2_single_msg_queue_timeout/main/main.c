#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "esp_log.h"

/* FreeRTOS.org includes. */
#include "freertos/FreeRTOSConfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "my_helper_fct.h"

static const char* TAG = "MsgTimeOut";


// const
// define the priority
#define TASK1_PRIORITY 2
#define TASK2_PRIORITY 2
#define TASK3_PRIORITY 3

#define TASK_STACK_SIZE 4096
#define TASK1_PERIOD_MS 500
#define QUEUE_DEPTH 	5

/* The task functions declaration */
void vTask1(void *pvParameters);
void vTask2(void *pvParameters);
void vTask3(void *pvParameters);

/* Message Queue declaration */
QueueHandle_t xMsgQ = NULL;

void app_main(void) {

	/* Create Message Queue */
	xMsgQ = xQueueCreate(QUEUE_DEPTH, sizeof(uint32_t));
	
	if (xMsgQ == NULL) {
		DISPLAYEC(TAG, COLOR_RED, "MsgQ cannot be created.");
		return;
	}

	/* Stop Scheduler */
	vTaskSuspendAll();

	/* Create 3 tasks. */
	// Task 1
	xTaskCreatePinnedToCore(
		vTask1,
		"Task1",
		TASK_STACK_SIZE,
		NULL,
		TASK1_PRIORITY,
		NULL,
		1
	);
	// Task 2
	xTaskCreatePinnedToCore(
		vTask2,
		"Task2",
		TASK_STACK_SIZE,
		NULL,
		TASK2_PRIORITY,
		NULL,
		0
	);
	// Task 3
	xTaskCreatePinnedToCore(
		vTask3,
		"Task3",
		TASK_STACK_SIZE,
		NULL,
		TASK3_PRIORITY,
		NULL,
		0
	);


	/* Continue Scheduler */
	xTaskResumeAll();	

	/* to ensure its exit is clean */
	vTaskDelete(NULL);
}
/*-----------------------------------------------------------*/

void vTask1(void *pvParameters) {

	uint32_t value = 0;

	TickType_t xLastWakeTime = xTaskGetTickCount();

	for (;;){
		// Post
		uint32_t result = xQueueSend(xMsgQ, &value, 0);
		// Check result
		if(result){
			DISPLAYC(COLOR_PURPLE, "Task 1, added message to MsgQ : %lu", value);
		}
		else
			DISPLAYC(COLOR_PURPLE, "Task 1, failed to add message to MsgQ : %lu", value);

		value++;
		// Compute time : 40 ms
		COMPUTE_IN_TIME_MS(40);
		// block periodically :500ms
		vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(TASK1_PERIOD_MS));
	}

}

void vTask2(void *pvParameters){
	uint32_t value = 0;

	for(;;){
		// wait for message
		if (xQueueReceive(xMsgQ, &value, pdMS_TO_TICKS(300)) == pdPASS){
			// display task number and message
			DISPLAYC(COLOR_OLIVE, "Task 2, mess = %lu", value);
			// Compute time : 30 ms
			COMPUTE_IN_TIME_MS(30);
		}
		else{
			DISPLAYC(COLOR_OLIVE, "Task 2, TimeOut!");
			COMPUTE_IN_TIME_MS(10);
		
		
		}
	}

}

void vTask3(void *pvParameters) {
	for(;;){
		DISPLAYC(COLOR_ORANGE, "Task 3 waitting...");

		vTaskDelay(pdMS_TO_TICKS(100));

		DISPLAYC(COLOR_ORANGE,"Task 3 running after 100 ms delay");
		
		COMPUTE_IN_TIME_MS(20);
	}

}
