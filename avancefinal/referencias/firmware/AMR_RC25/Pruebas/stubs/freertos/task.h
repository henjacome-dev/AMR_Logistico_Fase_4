#pragma once
using TaskHandle_t=void*;
inline int xTaskCreatePinnedToCore(void(*)(void*),const char*,int,void*,int,TaskHandle_t*t,int){*t=(void*)1;return 1;}
inline void xTaskNotifyGive(TaskHandle_t){} inline void vTaskDelay(int){} inline unsigned ulTaskNotifyTake(int,unsigned){return 1;}
