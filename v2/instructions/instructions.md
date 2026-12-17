# CAFFEINE Pod Instructions

This will need to be updated to something more user-friendly once settled on a final design. For now, this is a space to save notes on building a CAFFEINE Pod v2 that may help when drafting a more finalized document or when building a pod.

## Parts

ESP32S3 Dev Kit

Adafruit LSM6DSOX + LIS3MDL 9 DoF IMU

VL53L1X Distance Sensor

Breadboard and jumper cables (duh)

**yet to implement on current iteration**

photoresistor

sound sensor

## Building Notes

Solder pins on the sensors (the IMU can also just use a JST connector)

I first calibrated my IMU with [this guide](https://learn.adafruit.com/how-to-fuse-motion-sensor-data-into-ahrs-orientation-euler-quaternions/overview)

- I got best results by calibrating it while just connecting the sensor directly to an ESP32 with jumper wires, no breadboard
  - helped me swing around the IMU a lot more to get a good calibration
- Note, this still has drift (as expected), but I found it better than the last version

