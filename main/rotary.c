/*MIT License

Copyright (c) 2026 Mark Fernando

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

/*
 * Some parts of this code are based on or adapted from ESP-IDF examples
 * provided by Espressif.
 */

 
#include <stdio.h>
#include <driver/gpio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#define ROTARY_A 4
#define ROTARY_B 5
#define DUMMY_PIN 6 // change this according to the pin arrangement
#define GPIO_INPUT_PIN_SEL  ((1ULL<<ROTARY_A) | (1ULL<<ROTARY_B))
#define ESP_INTR_FLAG_DEFAULT 0

// eventbits
#define BIT_ROTARY	( 1 << 0 ) // 00000001
#define BIT_DUMMY	( 1 << 1 ) // 00000010

static QueueHandle_t gpio_evt_queue = NULL;

static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    uint32_t gpio_num = (uint32_t) arg;
    xQueueSendFromISR(gpio_evt_queue, &gpio_num, NULL);
}

struct data
{
    EventGroupHandle_t heartbeats_group;
    SemaphoreHandle_t xSemaphore;
    bool hearbeat;
    bool data;
    
};

void rotary_init(){
    
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.pin_bit_mask = GPIO_INPUT_PIN_SEL;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&io_conf);
    gpio_set_intr_type(ROTARY_A, GPIO_INTR_ANYEDGE);

    gpio_install_isr_service(ESP_INTR_FLAG_DEFAULT);
    gpio_isr_handler_add(ROTARY_A, gpio_isr_handler, (void*) ROTARY_A);
};


void watchdog(void *param){

    struct data *task_data = (struct data*)param;
    EventBits_t wdBits;
    const TickType_t xTicksToWait = 500 / portTICK_PERIOD_MS;
    

    while(true){
        wdBits = xEventGroupWaitBits(task_data->heartbeats_group, BIT_ROTARY, pdTRUE, pdFALSE, xTicksToWait);
        // wdBits = xEventGroupWaitBits(task_data->heartbeats_group, BIT_ROTARY | BIT_DUMMY, pdTRUE, pdFALSE, xTicksToWait);
        // 4th parameter -> with pdFALSE it waits for any bits. If you want to wait for all bits, use pdTRUE.

        if ((wdBits & BIT_ROTARY) == BIT_ROTARY){ 
            // condition if you have multiple sensors or actuators((wdBits & (BIT_ROTARY | BIT_DUMMY)) == (BIT_ROTARY | BIT_DUMMY))
            xSemaphoreTake(task_data->xSemaphore, portMAX_DELAY);
            if (task_data->data)
            {
                printf("rotary hearbeat good and data available\n");
            }else{
                printf("rotary hearbeat good\n");
            }
            xSemaphoreGive( task_data->xSemaphore);

        }else if ((wdBits & BIT_ROTARY) != BIT_ROTARY && !task_data->data) // change this also based on sensors or actuators
        {
            printf("rotary hearbeat nor data not available\n");
        }else if((wdBits & BIT_ROTARY) != BIT_ROTARY && task_data->data){
            printf("only data availble no heartbeat\n");
        }
        // Use required logic instead of printf in above if else block.

        xSemaphoreTake(task_data->xSemaphore, portMAX_DELAY);
        task_data->data = false; // resetting after each check
        xSemaphoreGive( task_data->xSemaphore);
        
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    
    // https://freertos.org/Documentation/02-Kernel/04-API-references/12-Event-groups-or-flags/04-xEventGroupWaitBits
}

void rotary_task(void *param){
    rotary_init();
    uint32_t rotary;
    struct data *task_data = (struct data*)param;
    
    while(true){
        
        xEventGroupSetBits(task_data->heartbeats_group, BIT_ROTARY);
        // heatbeat sends at the beginning of the cycle, if it gets stuck will detect in the next cycle

        if(xQueueReceive(gpio_evt_queue, &rotary, pdMS_TO_TICKS(500))){ 
            // if we use portMAXDELAY and no rotation then the hearbeat sends only once then this never execute since it waits forever
            // pdMS_TO_TICKS(500) this waits 500 ticks and continues. If data availbe it continues as soon as it arrives.
            //printf("interupt occurred\n");
            xSemaphoreTake(task_data->xSemaphore, portMAX_DELAY);
            task_data->data = true;
            xSemaphoreGive( task_data->xSemaphore);
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }

    // https://freertos.org/Documentation/02-Kernel/04-API-references/12-Event-groups-or-flags/05-xEventGroupSetBits
    // https://www.freertos.org/Documentation/02-Kernel/04-API-references/06-Queues/09-xQueueReceive
}

#if 1 
void template_task(void *param){
    // init the hardware
    // create necessary variables

    struct data *task_data = (struct data*)param;

    while(true){
        xEventGroupSetBits(task_data->heartbeats_group, BIT_DUMMY);
        // monitor the bit in watchdog task

        // implement how data handles 
        // use mutex if it access shared resources
        // xSemaphoreTake(task_data->xSemaphore, portMAX_DELAY); // take mutex
        // do the thing
        // xSemaphoreGive( task_data->xSemaphore); // give it back
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
#endif

int app_main(){

    gpio_evt_queue = xQueueCreate(10, sizeof(uint32_t));
    static struct data task_data;
    
    // Initially, I didn't use static, which caused a kernel panic.
    // The reason is that task_data was a local variable inside app_main().
    // When app_main() returned, the variable's lifetime ended.
    // However, the tasks continued trying to access it through a pointer, causing an invalid memory access.
    // Using static solves this because It keeps the variable throughout the lifetime of the program.
    
    task_data.heartbeats_group = xEventGroupCreate();
    task_data.xSemaphore = xSemaphoreCreateMutex();
    xTaskCreate(watchdog, "watchdog", 2048, &task_data, tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(rotary_task, "rotary", 2048, &task_data, tskIDLE_PRIORITY + 1, NULL);
    
    return 0;
}

// https://interrupt.memfault.com/blog/firmware-watchdog-best-practices
