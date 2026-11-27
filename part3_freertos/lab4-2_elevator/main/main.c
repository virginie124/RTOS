#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include "esp_log.h"

/* FreeRTOS.org includes. */
#include "freertos/FreeRTOSConfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "my_helper_fct.h"

static const char *TAG = "ELEVATOR";

/* Application constants */
#define STACK_SIZE 4096
#define NB_FLOORS 8
#define FLOORS_MASK ((1UL << NB_FLOORS) - 1)

/* Notification action of the SECOND call of each period (the first call always
 * uses eSetBits and is the reference).
 *   - eSetBits                  : Scenario 1 (default)
 *   - eSetValueWithoutOverwrite : Scenario 2 
 *   - eSetValueWithOverwrite    : Scenario 3
 */
#define ACTION eSetBits

/* Parameters of xTaskNotifyWait() for the Elevator task */
#define BITS_TO_CLEAR_ON_ENTRY ULONG_MAX
#define BITS_TO_CLEAR_ON_EXIT  0x00

/* Task Priority */
const uint32_t CALLS_TASK_PRIORITY = 5;
const uint32_t ELEVATOR_TASK_PRIORITY = 4;
const uint32_t DISPLAY_TASK_PRIORITY = 3;

/* Timing constants (ms) */
const uint32_t CALLS_PERIOD_MS = 250;
const uint32_t TRAVEL_TIME_PER_FLOOR_MS = 50;
const uint32_t DOOR_TIME_MS = 30;
const uint32_t DISPLAY_PERIOD_MS = 500;

/* Calls sequence : 2 calls (floor A, floor B) per cycle, count modulo 4 */
const uint32_t callSequence[4][2] = { {0, 3}, {5, 1}, {2, 7}, {6, 4} };

/* Task handles (used by xTaskNotify)
 * RequestEvent  = notification value of the Elevator task (bit n = call from floor n)
 * PositionEvent = notification value of the Display task (current floor) */
TaskHandle_t xElevatorHandle = NULL;
TaskHandle_t xDisplayHandle = NULL;

/* Tasks */
void vTaskCalls(void *pvParameters);
void vTaskElevator(void *pvParameters);
void vTaskDisplay(void *pvParameters);

/* Helper functions */
static uint32_t nearestFloor(uint32_t ulRequests, uint32_t ulCurrentFloor);
static void floorsToString(uint32_t ulRequests, char *pcBuffer);

/* Main function */
void app_main(void) {

	DISPLAYC(COLOR_GREEN, "Elevator controller started (%d floors)", NB_FLOORS);

	/* Stop scheduler */
	vTaskSuspendAll();

	/* Create Tasks */
	// To be completed: Calls (priority 5, Core 0),
	//                  Elevator (priority 4, Core 0),
	//                  Display (priority 3, Core 1)
	xTaskCreatePinnedToCore(
		vTaskCalls,
		"Calls",
		STACK_SIZE,
		NULL,
		CALLS_TASK_PRIORITY,
		NULL,
		0
	);
	xTaskCreatePinnedToCore(
		vTaskElevator,
		"Elevator",
		STACK_SIZE,
		NULL,
		ELEVATOR_TASK_PRIORITY,
		&xElevatorHandle,
		0
	);
	xTaskCreatePinnedToCore(
		vTaskDisplay,
		"Display",
		STACK_SIZE,
		NULL,
		DISPLAY_TASK_PRIORITY,
		&xDisplayHandle,
		1
	);

	/* Continue scheduler */
	xTaskResumeAll();

	/* to ensure its exit is clean */
	vTaskDelete(NULL);
}
/*-----------------------------------------------------------*/

/* Task Calls : simulates the passengers pressing the call buttons */
void vTaskCalls(void *pvParameters) {
	const TickType_t xPeriod = pdMS_TO_TICKS(CALLS_PERIOD_MS);
	TickType_t xLastWakeTime = xTaskGetTickCount();
	uint32_t count = 0;
	uint32_t ulFloorA, ulFloorB;
	BaseType_t xResult;

	for (;;) {
		// To be completed (see Calls algorithm)
		COMPUTE_IN_TIME_MS(20);
		ulFloorA = callSequence[count][0];
		ulFloorB = callSequence[count][1];
		DISPLAYC(COLOR_PURPLE, "Task Calls:call from floors %lu and %lu(count = %lu)", 
			(unsigned long)ulFloorA, (unsigned long)ulFloorB, (unsigned long)count);
		
		// first call
		xResult = xTaskNotify(xElevatorHandle, (1UL <<ulFloorA), eSetBits);
		// second call
		xResult = xTaskNotify(xElevatorHandle, (1UL <<ulFloorB), ACTION);
		if (xResult == pdFAIL){
			DISPLAYC(COLOR_RED, "Task Calls:call from floors %lu REJECTED (notification pending)", (unsigned long)ulFloorB);
		}
		// counter module 4
		count = (count + 1) % 4;
		xTaskDelayUntil(&xLastWakeTime, xPeriod);
	}
}

/* Task Elevator : serves all the requested floors (nearest floor first) */
void vTaskElevator(void *pvParameters) {
	uint32_t ulRequestEvent;
	uint32_t ulCurrentFloor = 0;
	uint32_t ulTarget;
	char strFloors[32];

	for (;;) {
		// To be completed (see Elevator algorithm)
		// Tip: floorsToString(ulRequestEvent, strFloors) converts the mask to a list of floors
		DISPLAYC(COLOR_OLIVE, "Task Elevator:waiting at floor %lu", (unsigned long)ulCurrentFloor);
		xTaskNotifyWait(BITS_TO_CLEAR_ON_ENTRY, BITS_TO_CLEAR_ON_EXIT, &ulRequestEvent, portMAX_DELAY);
		floorsToString(ulRequestEvent, strFloors);
		DISPLAYC(COLOR_OLIVE, "Task Elevator: requests =0x%02lx floors [%s]", (unsigned long)ulRequestEvent, strFloors);
		while((ulRequestEvent & FLOORS_MASK) != 0){
			ulTarget = nearestFloor(ulRequestEvent, ulCurrentFloor);
			while(ulCurrentFloor != ulTarget){
				COMPUTE_IN_TIME_MS(TRAVEL_TIME_PER_FLOOR_MS);
				if(ulCurrentFloor < ulTarget)
					ulCurrentFloor++;
				else
					ulCurrentFloor--;

				xTaskNotify(xDisplayHandle, ulCurrentFloor, eSetValueWithOverwrite);
			}
			DISPLAYC(COLOR_MAGENTA, "Task Elevator:doors open at floor %lu", (unsigned long)ulCurrentFloor);

			COMPUTE_IN_TIME_MS(DOOR_TIME_MS);

			ulRequestEvent &= ~(1UL << ulTarget);
		}

	}
}

/* Task Display : periodic refresh of the floor indicator */
void vTaskDisplay(void *pvParameters) {
	const TickType_t xPeriod = pdMS_TO_TICKS(DISPLAY_PERIOD_MS);
	TickType_t xLastWakeTime = xTaskGetTickCount();
	uint32_t ulFloor;

	for (;;) {
		// To be completed (see Display algorithm)
		if (xTaskNotifyWait(0, 0, &ulFloor, 0) == pdTRUE){
			DISPLAYC(COLOR_CYAN, "Task Display:elevator at floor %lu", (unsigned long)ulFloor);
		}
		else{
			DISPLAYC(COLOR_GRAY, "Task Display:no movement");
		}
		xTaskDelayUntil(&xLastWakeTime, xPeriod);
	}
}

/*-----------------------------------------------------------*/
/* Helper functions                                          */

/* Returns the requested floor closest to the current floor */
static uint32_t nearestFloor(uint32_t ulRequests, uint32_t ulCurrentFloor) {
	uint32_t ulBest = ulCurrentFloor;
	int iBestDistance = NB_FLOORS + 1;
	int iDistance;

	for (uint32_t floor = 0; floor < NB_FLOORS; floor++) {
		if (ulRequests & (1UL << floor)) {
			iDistance = abs((int)floor - (int)ulCurrentFloor);
			if (iDistance < iBestDistance) {
				iBestDistance = iDistance;
				ulBest = floor;
			}
		}
	}
	return ulBest;
}

/* Converts the request mask to a string, ex: 0x09 -> "0 3" */
static void floorsToString(uint32_t ulRequests, char *pcBuffer) {
	char *p = pcBuffer;

	*p = '\0';
	for (uint32_t floor = 0; floor < NB_FLOORS; floor++) {
		if (ulRequests & (1UL << floor)) {
			p += sprintf(p, "%s%lu", (p == pcBuffer) ? "" : " ", floor);
		}
	}
}