#include <stdio.h>
#include <driver/gpio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#define ROTARY_A 4
#define ROTARY_B 5
#define GPIO_INPUT_PIN_SEL  ((1ULL<<ROTARY_A) | (1ULL<<ROTARY_B))
#define ESP_INTR_FLAG_DEFAULT 0

// eventbits
#define BIT_ROTARY	( 1 << 0 ) // 00000001
#define BIT_SENSOR_1	( 1 << 1 ) // 00000010

static QueueHandle_t gpio_evt_queue = NULL;

static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    uint32_t gpio_num = (uint32_t) arg;
    xQueueSendFromISR(gpio_evt_queue, &gpio_num, NULL);
}
// static – only accessible within this C file.
// static as vaiable -> A normal local variable is created when the function runs and its lifetime ends when the function returns.
//                      A static local variable keeps its value between function calls.
// IRAM_ATTR – places the function in instruction RAM
// By using IRAM_ATTR, you tell ESP-IDF to place the ISR's instructions in internal RAM, allowing it to execute even when flash access is unavailable

void watchdog(void *param){

    EventBits_t wdBits;

    // https://freertos.org/Documentation/02-Kernel/04-API-references/12-Event-groups-or-flags/05-xEventGroupSetBits
    


    while(true){
        printf("Welcome to watchdog\n");
        vTaskDelay(pdMS_TO_TICKS(500));
        // built a system that gets hearbeat from every tasks. When time passes and no hearbeat, that means a task hangs.
        // Then we need to reset the system
        // advanced -> if the system keep hanging then we need to fix it. no idea yet
    
    }
    
}

void rotary_init(){
    
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.pin_bit_mask = GPIO_INPUT_PIN_SEL;
    //set as input mode
    io_conf.mode = GPIO_MODE_INPUT;
    //enable pull-up mode
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&io_conf);
    gpio_set_intr_type(ROTARY_A, GPIO_INTR_ANYEDGE);

    gpio_install_isr_service(ESP_INTR_FLAG_DEFAULT);
    gpio_isr_handler_add(ROTARY_A, gpio_isr_handler, (void*) ROTARY_A);
};


void rotary_task(void *param){
    rotary_init();
    uint32_t rotary;
    while(true){
        #if 1

        if(xQueueReceive(gpio_evt_queue, &rotary, portMAX_DELAY)){           
            printf("interupt occured\n");
        }

        #endif
        
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    // https://www.freertos.org/Documentation/02-Kernel/04-API-references/06-Queues/09-xQueueReceive
}


int app_main(){

    gpio_evt_queue = xQueueCreate(10, sizeof(uint32_t));
    EventGroupHandle_t heartbeats_group = xEventGroupCreate();
    xTaskCreate(watchdog, "watchdog", 2048, NULL, tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(rotary_task, "rotary", 2048, NULL, tskIDLE_PRIORITY + 1, NULL);
    
    return 0;
}

// https://interrupt.memfault.com/blog/firmware-watchdog-best-practices
