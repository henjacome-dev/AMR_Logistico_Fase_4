#pragma once
#include <Arduino.h>
using ledc_mode_t=int;using ledc_timer_t=int;using ledc_channel_t=int;
constexpr int LEDC_HIGH_SPEED_MODE=0,LEDC_TIMER_2=2,LEDC_CHANNEL_4=4,LEDC_CHANNEL_5=5,LEDC_TIMER_10_BIT=10,LEDC_AUTO_CLK=0,LEDC_INTR_DISABLE=0,ESP_OK=0;
struct ledc_timer_config_t{int speed_mode,timer_num,duty_resolution,freq_hz,clk_cfg;};
struct ledc_channel_config_t{int speed_mode,timer_sel,intr_type,duty,hpoint,channel,gpio_num;};
inline int ledc_timer_config(ledc_timer_config_t*){return 0;}inline int ledc_channel_config(ledc_channel_config_t*){return 0;}
inline int ledc_set_duty(int,int ch,uint32_t v){if(fail)return -1;duty[ch]=v;return 0;}inline int ledc_update_duty(int,int){return fail?-1:0;}
