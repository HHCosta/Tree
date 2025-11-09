
# Tree Health Monitoring System

A comprehensive IoT system for monitoring tree health indicators using Arduino and LoRa communication.

## 📋 Project Overview

This system monitors various tree health parameters and transmits them wirelessly to a central receiver, which then uploads the data to Google Sheets for analysis and storage.

### System Components
- **Transmitter**: Arduino device with multiple sensors that collects tree health data
- **Receiver**: Arduino device that receives LoRa transmissions and forwards via USB
- **Node.js Bridge**: Processes serial data and uploads to Google Sheets

## 🛠 Hardware Requirements

### Transmitter Components
- Arduino Board
- LoRa E49400T20D Module
- DHT22 Sensor (Air Temperature & Humidity)
- DS18B20 Sensor (Soil Temperature)
- FC-28 Soil Moisture Sensor
- 2x HC-SR04 Ultrasonic Sensors (for trunk diameter)
- Jumper Wires & Breadboard

### Receiver Components
- Arduino Board
- LoRa E49400T20D Module
- USB Cable for computer connection

## 📁 File Structure

├── Transmitter.ino - Sensor data collection & LoRa transmission  
├── Receiver.ino - LoRa reception & USB serial output  
└── Receiver.js - Node.js Google Sheets integration

## 🔧 Installation & Setup

### 1. Transmitter Setup

#### Wiring Connections
DHT22 -> Pin 3  
DS18B20 -> Pin 4  
Soil Sensor -> A0  
Ultrasonic1 -> Trig:5, Echo:6  
Ultrasonic2 -> Trig:8, Echo:7  
LoRa RX -> Pin 12  
LoRa TX -> Pin 11  
LoRa M0 -> Pin 9  
LoRa M1 -> Pin 10  
LoRa AUX -> Pin 13

#### Features
- Unique device ID generation stored in EEPROM
- Multiple sensor data collection
- LoRa wireless transmission every 10 seconds
- Automatic dry soil detection

### 2. Receiver Setup

#### Wiring Connections
LoRa RX -> Pin 2  
LoRa TX -> Pin 3  
LoRa M0 -> Pin 12  
LoRa M1 -> Pin 11  
LoRa AUX -> Pin 13


#### Features
- LoRa data reception
- CSV format serial output
- Data validation and parsing

### 3. Node.js Setup

#### Prerequisites
```bash
npm install axios serialport @serialport/parser-readline form-data
```
#### Configuration

-   Update COM port in `Receiver.js` (line 8)
    
-   Ensure Google Forms URL is correct (line 45)

📊 **Data Parameters**

The system monitors the following tree health indicators:

| Parameter | Sensor | Unit | Description |
|-----------|--------|------|-------------|
| Air Humidity | DHT22 | % | Relative air humidity |
| Air Temperature | DHT22 | °C | Ambient air temperature |
| Soil Temperature | DS18B20 | °C | Temperature at root level |
| Soil Moisture | FC-28 | % | Soil humidity percentage |
| Trunk Diameter | Ultrasonic | cm | Tree Diameter at Breast Height (DAP) |
| Dry Soil Alert | Calculated | Boolean | Soil moisture below 40% |

## 🔄 Data Flow

1.  **Collection**: Transmitter reads all sensors every 10 seconds
    
2.  **Transmission**: Data sent via LoRa in formatted message
    
3.  **Reception**: Receiver captures LoRa messages
    
4.  **Processing**: Data parsed and converted to CSV format
    
5.  **Upload**: Node.js sends data to Google Sheets via Forms

### Message Format
```text
HD:1001,DV:001,AR:65.0%,25.5C|SOLO:22.3C,45%|DAP:15.5cm
```
### CSV Output
```text
TIMESTAMP,HEADER,DEVICE_ID,UMIDADE_AR,TEMP_AR,TEMP_SOLO,UMIDADE_SOLO,DAP,SOLO_SECO
12:30:45,1001,001,65.0,25.5,22.3,45,15.5,NAO
```
## ⚙️ Configuration

### LoRa Module Settings

-   **Mode**: Normal (M0=0, M1=0)
    
-   **Baud Rate**: 9600
    
-   **Frequency**: 915MHz (region dependent)
    

### Sensor Calibration

-   Soil moisture mapping: `268` (wet) to `998` (dry)
    
-   Dry soil threshold: `759` (40% moisture)
    
-   Sensor distance: `30.0 cm` between ultrasonic sensors
    

## 🚀 Usage

1.  **Upload Transmitter.ino** to transmitter Arduino
    
2.  **Upload Receiver.ino** to receiver Arduino
    
3.  **Connect receiver** to computer via USB
    
4.  **Run Node.js application**:
```bash
node Receiver.js
```
5.  **Monitor serial output** for data transmission
    

## 📈 Google Sheets Integration

The system uses Google Forms to populate a spreadsheet:

1.  Create a Google Form with fields matching the CSV structure
    
2.  Update the form URL in `Receiver.js`
    
3.  Data will automatically populate the linked spreadsheet
## 📊 Data Visualization

### Charts Overview
![Charts Dashboard](./Screenshots/Chart.png)
*Figure 1: Graphical representation of tree health metrics over time including temperature trends, soil moisture levels, and trunk diameter measurements.*

### Data Table
![Data Table](./Screenshots/Table.png)
*Figure 2: Tabular view of collected sensor data showing timestamped readings from all connected devices with soil moisture alerts.*

## 📈 Analysis

The screenshots above demonstrate:

**Charts.png**:
- Real-time monitoring of environmental parameters
- Historical trends for seasonal analysis
- Correlation between different health indicators
- Alert thresholds visualization

**Table.png**:
- Raw data structure and format
- Device ID tracking for multiple trees
- Soil moisture status (SIM/NAO for dry/not dry)
- Complete dataset ready for export and analysis
    

## 🔍 Troubleshooting

### Common Issues

-   **No LoRa communication**: Check wiring and module power
    
-   **Serial port errors**: Verify COM port in Node.js code
    
-   **Sensor reading failures**: Check sensor connections and power
    
-   **Google Forms errors**: Verify form field IDs match the code
    

### Debugging

-   Both transmitter and receiver include serial output for monitoring
    
-   Node.js application logs all processed data
    
-   Check Arduino Serial Monitor for transmission status
    

## 📝 Notes

-   Device IDs are automatically generated and stored in EEPROM
    
-   System includes error handling for sensor failures
    
-   LoRa modules should be configured for the same frequency
    
-   Google Forms submission handles redirect responses automatically
    

## 🔒 Power Considerations

-   Transmitter can be battery-powered for field deployment
    
-   Consider sleep modes for power conservation in continuous operation
    
-   Receiver typically USB-powered from host computer
    

## 📄 License

This project is designed for environmental monitoring and research purposes.

