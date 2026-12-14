# 🤖 IoT-Based Industrial Monitoring Rover & Environment Monitoring System

An intelligent IoT-based robotic monitoring system designed to monitor industrial environments, detect hazardous conditions, and provide real-time environmental data through a web-based dashboard.

The system integrates robotics, embedded systems, and Internet of Things (IoT) technologies to improve industrial safety through remote monitoring, obstacle detection, and automated hazard alerts.

---

## 📌 Project Overview

The **IoT-Based Industrial Monitoring Rover** is designed to assist in monitoring industrial environments where continuous human supervision may be difficult or potentially hazardous.

The rover uses multiple sensors to collect environmental information, including gas concentration, temperature, humidity, moisture, flame detection, and obstacle distance.

The collected data is processed by microcontrollers and transmitted to an IoT-based web dashboard, allowing users to monitor environmental conditions, view sensor readings, and receive alerts when abnormal conditions are detected.

The project combines a mobile robotic platform with an environmental monitoring system to provide an intelligent and efficient industrial surveillance solution.

## 🎯 Objectives

- Develop an IoT-enabled mobile rover for industrial monitoring.
- Monitor environmental conditions using multiple sensors.
- Detect potentially hazardous gas leakage and fire conditions.
- Implement obstacle detection for safer rover movement.
- Enable real-time remote monitoring through a web dashboard.
- Generate alerts when sensor readings exceed predefined thresholds.
- Maintain historical sensor data for analysis and reporting.

## ✨ Key Features

- **Real-Time Environmental Monitoring:** Continuously monitors temperature, humidity, gas levels, and moisture.
- **Gas Leakage Detection:** Uses MQ-series sensors to identify potentially hazardous gas conditions.
- **Fire Detection:** Detects flame conditions using a flame sensor.
- **Obstacle Detection:** Uses ultrasonic sensing for distance measurement and obstacle awareness.
- **IoT Connectivity:** Transmits sensor information to a web-based monitoring interface.
- **Interactive Dashboard:** Displays sensor readings and system status.
- **Alert Management:** Provides notifications when abnormal environmental conditions are detected.
- **Data Analytics:** Supports visualization and analysis of collected sensor information.
- **Report Generation:** Provides downloadable environmental monitoring reports.
- **Remote Monitoring:** Enables users to observe system conditions through a connected device.

## 🛠️ Hardware Components

| Component | Purpose |
|---|---|
| ESP32 Development Board | Sensor processing and robotic control |
| ESP8266 NodeMCU | IoT communication and data transmission |
| MQ-9 Gas Sensor | Gas and carbon monoxide detection |
| MQ-135 Air Quality Sensor | Air quality monitoring |
| DHT11 Sensor | Temperature and humidity measurement |
| Soil Moisture Sensor | Moisture detection |
| Flame Sensor | Fire/flame detection |
| Ultrasonic Sensor (HC-SR04) | Obstacle detection and distance measurement |
| Servo Motor | Sensor positioning or scanning mechanism |
| DC Motors | Rover movement |
| Motor Driver | DC motor control |
| Buzzer | Audible hazard alerts |
| Battery | Power supply |
| Rover Chassis | Robotic platform |

## 💻 Technologies Used

| Technology | Application |
|---|---|
| Embedded C / Arduino IDE | Microcontroller programming |
| ESP32 | Embedded processing and control |
| ESP8266 | Wireless communication |
| HTML5 | Dashboard structure |
| CSS3 | Dashboard styling |
| JavaScript | Dashboard interactions |
| PHP | Server-side processing |
| MySQL | Sensor data storage |
| XAMPP | Local development environment |
| Chart.js | Data visualization |

## 🏗️ System Architecture

The project uses a distributed microcontroller architecture consisting of two ESP32 boards and one ESP8266 board.

1. **ESP32 – Rover Control:** Handles robotic movement, ultrasonic obstacle detection, and servo motor operations.
2. **ESP32 – Environmental Monitoring:** Interfaces with environmental sensors and processes sensor readings.
3. **ESP8266 – IoT Communication:** Collects and transmits monitoring data to the web-based platform.

The web application receives the transmitted information, processes the readings, stores relevant data, and displays it through an interactive dashboard.

### System Workflow

```text
      Environmental Sensors
               |
               v
        ESP32 Controller
               |
               v
        Sensor Processing
               |
               v
         ESP8266 NodeMCU
               |
          Wi-Fi Network
               |
               v
        Web Server (PHP)
               |
               v
          MySQL Database
               |
               v
       Web Monitoring Dashboard
               |
       +-------+--------+
       |       |        |
       v       v        v
    Analytics Alerts  Reports
```

## 📊 Dashboard Modules

The web-based monitoring interface is organized into the following modules:

| Module | Description |
|---|---|
| Dashboard | Displays live sensor readings and overall system status. |
| Analytics | Visualizes environmental data using charts. |
| Alerts | Displays detected hazardous conditions. |
| Reports | Generates downloadable monitoring reports. |
| Sensor Status | Displays the connectivity and operational status of sensors. |
| System Information | Provides hardware and system details. |
| About | Displays project information and development details. |

## ⚙️ Working Principle

1. Environmental sensors continuously collect information from the surrounding environment.
2. The ESP32 microcontrollers process the sensor readings.
3. The ESP8266 establishes wireless communication and transmits the collected information.
4. The PHP backend receives the sensor data.
5. MySQL stores the relevant monitoring information.
6. The web dashboard displays real-time readings and graphical representations.
7. When a hazardous condition is identified, the system activates the alert mechanism.
8. Users can monitor the system remotely and generate reports for further analysis.

## 🚀 Installation and Setup

### Prerequisites

- Arduino IDE
- ESP32 and ESP8266 board packages
- Required sensor libraries
- XAMPP Server
- Web browser
- USB cables and hardware components

### Step 1: Clone the Repository

```bash
git clone https://github.com/YogeshSuryawanshi01/Industrial-Monitoring-Rover.git
```

```bash
cd Industrial-Monitoring-Rover
```

### Step 2: Configure the Hardware

- Connect the sensors to their respective microcontroller pins.
- Connect the motor driver to the rover motors and controller.
- Connect the buzzer and servo motor.
- Verify all power and ground connections.

### Step 3: Configure the Microcontrollers

- Open the respective firmware projects in Arduino IDE.
- Select the correct ESP32 or ESP8266 development board.
- Configure the Wi-Fi SSID and password.
- Update the server endpoint and communication settings.
- Upload the firmware to the respective boards.

### Step 4: Configure the Web Application

1. Install and start XAMPP.
2. Start Apache and MySQL.
3. Copy the web application folder into the `htdocs` directory.
4. Open phpMyAdmin.
5. Create and import the project database.
6. Update the database connection configuration.

### Step 5: Run the Application

Open the browser and navigate to:

```text
http://localhost/Industrial-Monitoring-Rover/
```

Ensure the microcontrollers and web server are connected to the appropriate network.

## 🔮 Future Scope

- AI-based environmental hazard prediction.
- GPS-based industrial location tracking.
- Autonomous navigation and path planning.
- Cloud-based data storage and remote access.
- Mobile application integration.
- Advanced computer vision for industrial surveillance.
- Predictive maintenance using machine learning.
- Integration with industrial safety management systems.

## 🎓 Applications

- Manufacturing industries
- Industrial warehouses
- Chemical processing facilities
- Hazardous working environments
- Industrial safety monitoring
- Remote environmental surveillance

## 👨‍💻 Project Development

**Project Title:** IoT-Based Industrial Monitoring Rover & Environment Monitoring System

**Domain:** Internet of Things (IoT), Robotics, Embedded Systems and Web Development

**Developed By:** Third Year B.E. Computer Science Students

**Institute:** Dr. D. Y. Patil Technical Campus, Varale, Talegaon Dabhade, Pune

**Department:** Computer Science

## 📜 License

This project is developed for academic and educational purposes. You are welcome to explore and learn from the implementation. Please provide appropriate credit when reusing the project.

---

⭐ If you find this project interesting, consider giving the repository a star!

**Bringing Intelligent Robotics and IoT Together for Safer Industrial Environments.**
