# CAFFEINE
**Collaborative Affordable Framework For Experiments In Networked Electronics**

<p align="center">
  <img src="https://github.com/scottericpetersen/CAFFEINE/blob/main/prototype_100.png" />
</p>

This repository contains files pertaining to the CAFFEINE project, an ongoing research project undertaken by the Open Music Initiative at Yale University. 

## Description

CAFFEINE is a mixed hardware/software framework that enables real-time low-latency sonification of sensor data from wearable embedded systems. The framework utilizes a many-to-many network topology, allowing unlimited pods and clients, constrained only by hardware availability. Wireless, battery-powered pods, built around the ESP32 microcontroller platform, host sensor arrays that capture diverse data, including motion, sound, distance, and light. Data are transmitted to a broker program that routes them to registered clients for sonification or further processing. CAFFEINE prioritizes accessibility and affordability, designed for artists and musicians with minimal technical expertise. Its extensible architecture supports creative applications, from live movement sonification to environmental data-driven compositions, reducing barriers to networked sensor technologies.

## File Directory

Below is a brief description of files found in the CAFFEINE repository

- **v1**: this directory contains the first version of the CAFFEINE pod, which used an MPU6050, HC-SR04, a sound sensor, and a photoresistor
	- **client_files**: these are example files showing how to receive and use data from the pods. Currently, there are SuperCollider and Max/MSP examples.
	- **osc_programs**: this folder contains the OSC version of the pod and broker programs.
	- **CAD**: contains CAD files for the enclosure
	- **instructions**: contains instructions for building and setting up v1 of the CAFFEINE pod 
- **v2**: this directory contains the new (in-progress) version of the CAFFEINE pod, which replaces the MPU6050 with an LSM6DSOX + LIS3MDL
	- **client_files**: these are example files showing how to receive and use data from the pods. Currently, there are Max/MSP examples.
	- **osc_programs**: this folder contains the OSC version of the pod and broker programs.
	- **instructions**: contains instructions for building and setting up v2 of the CAFFEINE pod
- **paper**: contains the CAFFEINE ICMC 2025 paper and test result files
- **depricated**: contains depricated versions of the CAFFEINE software. We do not recommend using the versions in this file.
- **utilities**: this folder contains the test suite of programs used to procure analysis data of data transmission rates for the CAFFEINE paper.

