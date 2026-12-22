# Drone Simulator using esp32 and mpu6050

An MPU-6050 motion sensor on an ESP32 controls a 3D drone in your browser.
Tilt the sensor and the drone tilts with it, in real time.

![Drone Simulation](simulation_page.jpeg)

## Working principle

1. A FreeRTOS task reads the MPU-6050 over I2C every 50 ms.
2. Calibration offsets are subtracted from the accelerometer and gyroscope values.
3. Roll and pitch are calculated from the accelerometer with `atan2`;
   yaw is integrated from the gyroscope.
4. The ESP32 serves a web page at `/` and sends the angles as JSON over a WebSocket at `/ws`.
5. The page draws the drone and shows the raw readings.

## Hardware

| Part | Connection |
|---|---|
| ESP32 dev board | n/a |
| MPU-6050 | SDA to GPIO21, SCL to GPIO22, address 0x68 |


## Calibration

Place the sensor flat and still, average a few hundred readings, and use the
averages as offsets in `main/main.c`. The values there are for my sensor
and need to be redone for yours.

## Limitations

- Roll and pitch come straight from the accelerometer, so they are noisy
  when the board moves quickly.
- Yaw drifts over time because it comes only from the gyroscope.
- The calibration numbers shown on the web page are fixed text.

## Future implementations

- Add a complementary filter to combine gyro and accelerometer.
- Send the real calibration values to the page.

## What I learned

I2C with the ESP-IDF `i2c_master` driver, FreeRTOS tasks, running an HTTP and
WebSocket server on the ESP32, and basic sensor calibration.
