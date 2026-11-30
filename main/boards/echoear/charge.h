#ifndef CHARGE_H
#define CHARGE_H

#include "i2c_device.h"
#include <driver/i2c_master.h>
#include <driver/temperature_sensor.h>
#include <cstdint>

class Charge : public I2cDevice {
public:
    Charge(i2c_master_bus_handle_t i2c_bus, uint8_t addr);
    ~Charge();

    void Printcharge();
    static void TaskFunction(void *pvParameters);

    int16_t battery_voltage_mv() const { return battery_voltage_mv_; }
    int16_t battery_current_ma() const { return battery_current_ma_; }
    float temperature_c() const { return temperature_c_; }
    bool has_temperature() const { return has_temperature_; }

private:
    uint8_t* read_buffer_ = nullptr;
    int16_t battery_voltage_mv_ = 0;
    int16_t battery_current_ma_ = 0;
    float temperature_c_ = 0.0f;
    bool has_temperature_ = false;
};

#endif // CHARGE_H
