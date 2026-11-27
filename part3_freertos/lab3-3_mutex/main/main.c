/****************************************************************************
 * Copyright (C) 2020 by Fabrice Muller                                     *
 *                                                                          *
 * This file is useful for ESP32 Design course.                             *
 *                                                                          *
 ****************************************************************************/

/**
 * @file lab3-1_main.c
 * @author Fabrice Muller
 * @date 6 Oct. 2026
 * @brief File containing the lab3-1 of Part 3.
 *
 * @see https://github.com/fmuller-pns/esp32-vscode-project-template
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <string.h>
#include "esp_log.h"

/* FreeRTOS.org includes. */
#include "freertos/FreeRTOSConfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "my_helper_fct.h"

static const char *TAG = "SEM";

/* Application constants */
#define STACK_SIZE 4096
#define TABLE_SIZE 4300

/* Task Priority */
const uint32_t TIMER_TASK_PRIORITY = 5;
const uint32_t INC_TABLE_TASK_PRIORITY = 3;
const uint32_t DEC_TABLE_TASK_PRIORITY = 3;
const uint32_t INSPECTOR_TASK_PRIORITY = 4;

/* Communications */
//SemaphoreHandle_t xSemClk;
SemaphoreHandle_t xSemIncTab;
SemaphoreHandle_t xSemDecTab;
#define MAX_SEM  2
#define INITIAL_VALUE  0

/* Tasks */
void vTaskTimer(void *pvParameters);
void vTaskIncTable(void *pvParameters);
void vTaskDecTable(void *pvParameters);
void vTaskInspector(void *pvParameters);

/* constNumber for Inc Table */
const uint32_t constNumber = 10;

/* Datas */
int Table[TABLE_SIZE];

/* Main function */
void app_main(void) {

	/* Init Table */
	memset(Table, 0, TABLE_SIZE * sizeof(int));

	/* Create semaphore */
	xSemIncTab = xSemaphoreCreateBinary();
	xSemDecTab = xSemaphoreCreateBinary();

	/* Stop scheduler */
	vTaskSuspendAll();

	/* Create Tasks */
	xTaskCreatePinnedToCore(
		vTaskTimer,
		"Timer",
		STACK_SIZE,
		NULL,
		TIMER_TASK_PRIORITY,
		NULL,
		0
	);
	xTaskCreatePinnedToCore(
		vTaskIncTable,
		"IncTable",
		STACK_SIZE,
		(void *)&constNumber,
		INC_TABLE_TASK_PRIORITY,
		NULL,
		0
	);
	xTaskCreatePinnedToCore(
		vTaskDecTable,
		"DecTable",
		STACK_SIZE,
		NULL,
		DEC_TABLE_TASK_PRIORITY,
		NULL,
		1
	);
	xTaskCreatePinnedToCore(
		vTaskInspector,
		"Inspector",
		STACK_SIZE,
		NULL,
		INSPECTOR_TASK_PRIORITY,
		NULL,
		1
	);
	/* Continue scheduler */
	xTaskResumeAll();

	/* to ensure its exit is clean */
	vTaskDelete(NULL);
}
/*-----------------------------------------------------------*/

void vTaskTimer(void *pvParameters) {
	TickType_t xLastWakeTime = xTaskGetTickCount();

	for(;;){
		COMPUTE_IN_TIME_MS(20);

		DISPLAYC(COLOR_PURPLE, "Task Timer:give first CLK");
		xSemaphoreGive(xSemIncTab);

		DISPLAYC(COLOR_PURPLE, "Task Timer:give second CLK");
		xSemaphoreGive(xSemDecTab);

		xTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(250));
	}
}

void vTaskIncTable(void *pvParameters) {
	uint32_t ActivationNumber = 0;
	//uint32_t cn = const (uint32_t *)pvParameters;
	const int cn = (int)*(const uint32_t *)pvParameters;

	for(;;){
		xSemaphoreTake(xSemIncTab, portMAX_DELAY);
		
		if(ActivationNumber==0){
			DISPLAYC(COLOR_OLIVE, "Task IncTable is starting computation");
			for(int index=0; index<TABLE_SIZE; index++){
				COMPUTE_IN_TIME_US(12);
				Table[index] = Table[index] + cn;
			}
			ActivationNumber = 4;
			DISPLAYC(COLOR_OLIVE, "Task IncTable is ending computation");
		}
		else{
			ActivationNumber = ActivationNumber - 1;
			DISPLAYC(COLOR_OLIVE, "Task IncTable is decremening NbActivations : %lu", ActivationNumber);
		}
	}
}

void vTaskDecTable(void *pvParameters) {
	for(;;){
		xSemaphoreTake(xSemDecTab, portMAX_DELAY);
		DISPLAYC(COLOR_MAGENTA, "Task DecTable is starting computation");
		for(int index=0; index<TABLE_SIZE; index++){
			COMPUTE_IN_TIME_US(12);
			Table[index] = Table[index] - 1;
		}
		DISPLAYC(COLOR_MAGENTA, "Task DecTable is ending computation");
	}
}
void vTaskInspector(void *pvParameters) {
	for(;;){

		DISPLAYC(COLOR_ORANGE, "Task Inspector is checking");

		int refrence = Table[0]

	}
}