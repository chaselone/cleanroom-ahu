/* net.h —— WiFi + Web（内嵌 HMI）+ Modbus TCP 从站
   默认开热点 AP，手机/电脑连上后：
     浏览器  http://192.168.4.1/          完整 HMI（内嵌在固件里，不用 LittleFS）
     摩尔信使 Modbus TCP 192.168.4.1:502  单元号 1，寄存器地址见 docs/点表.csv
   若填了 STA 的 SSID，会同时连现场路由器，两个口都能访问。 */
#pragma once

#include <Arduino.h>
#include "config.h"

void netBegin();
void netPoll();
bool netOnline();
