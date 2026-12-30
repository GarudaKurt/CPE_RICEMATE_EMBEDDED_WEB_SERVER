#ifndef RICE_MATE_UART_MODULE_H
#define RICE_MATE_UART_MODULE_H

#include "SensorData.h"
namespace UARTModule {
bool begin();
bool read(SensorData::Reading &reading, uint32_t &receivedMs, SensorData::Result &result);
}
#endif
