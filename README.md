# Solar Notifier

A comprehensive IoT project for solar panel monitoring and alert notifications. This project combines embedded firmware running on a microcontroller with a Node.js backend for data processing and analytics.

## Project Structure

- **firmware/** - PlatformIO-based embedded firmware for the microcontroller
  - Alert engine for notification logic
  - Communication modules (WiFi, HTTP, LoRa)
  - Display drivers (LCD, RGB LED)
  - Sensor integrations (ADS1115, LDR, Rain sensor)
  
- **backend/** - Node.js backend server
  - RESTful API for readings and alerts
  - WebSocket support for real-time updates
  - AI-powered analysis service
  - Database integration

## Getting Started

### Firmware Setup
```bash
cd firmware
# Use PlatformIO CLI to build and upload
platformio run --target upload
```

### Backend Setup
```bash
cd backend
npm install
npm run dev
```

## Features

- Real-time solar panel monitoring
- Automated alert system
- Historical data analytics
- Web dashboard integration
- LoRa and WiFi connectivity

## License

[Add your license here]

## Author

[Your name/organization]
# solar-dust-notifier-backend
