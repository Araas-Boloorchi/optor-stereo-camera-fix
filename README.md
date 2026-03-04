# Optor VI Stereo Camera SDK Fix

A working C++ SDK for the Optor VI Stereo Camera sensor. 

The [official Optor VI Sensor SDK repository](https://github.com/optor-vis/optor_vi-stereo-v1) does not work out of the box due to critical bugs in device enumeration and configuration parsing. I just wanted to get my Optor stereo camera running on my machine, so I fixed the SDK and wrote this implementation.

This SDK provides access to synchronized stereo image feeds and IMU data. It communicates directly with the Optor hardware via USB using the Cypress FX2 interface and reads IMU data over a serial UART connection.

---

## Features

- Stereo camera capture (left and right) at VGA (640x480) or WVGA (752x480) resolution
- 6-axis IMU data streaming (gyroscope, accelerometer, quaternion orientation)
- Configurable camera modes via `optor_VISensor_Setups.txt`
- Adjustable exposure, gain, frame rate, and resolution settings
- Timestamp-synchronized image and IMU data

---

## Hardware Requirements

- Optor VI Stereo Camera sensor
- Two USB ports (one for each camera chip on the sensor)
- One additional USB port for the IMU serial connection (Silicon Labs CP210x USB-to-UART bridge)

---

## Software Dependencies

Install the following packages on Ubuntu (tested on Ubuntu 22.04 under WSL2):

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libusb-1.0-0-dev libopencv-dev
```

### WSL2-Specific Setup (Windows Host)

If running under WSL2, the Optor USB devices must be forwarded from the Windows host using [usbipd-win](https://github.com/dorssel/usbipd-win):

1. Install usbipd-win on Windows:
   ```powershell
   winget install usbipd
   ```

2. List connected USB devices:
   ```powershell
   usbipd list
   ```
   You should see three Optor-related devices:
   - Two entries for `UsbCameraV101` (VID:PID `04b4:1003`) -- left and right cameras
   - One entry for `Silicon Labs CP210x USB to UART Bridge` (VID:PID `10c4:ea60`) -- IMU

3. Bind and attach all three devices (replace bus IDs as needed):
   ```powershell
   usbipd bind --busid 3-1 --force
   usbipd bind --busid 3-2 --force
   usbipd bind --busid 3-3 --force
   usbipd attach --wsl --busid 3-1
   usbipd attach --wsl --busid 3-2
   usbipd attach --wsl --busid 3-3
   ```

4. Set permissions inside WSL:
   ```bash
   sudo chmod -R 777 /dev/bus/usb
   sudo chmod 777 /dev/ttyUSB0
   ```

---

## Building

```bash
mkdir -p build && cd build
cmake ..
make
```

---

## Running

From the `build/` directory:

```bash
export DISPLAY=:0   # Required for OpenCV GUI under WSLg
./optor_test
```

Expected output when all devices are connected:

```
Loading Settings File...
Successfully opened settings file!
Image resolution: 752 x 480
Number of device of interest found: 2
Left camera found!
Right camera found!
Left camera: OPEN
Right camera: OPEN
visensor_open_port success...
IMU port opened successfully.

>>> Stereo Camera and IMU feeds are running. Press Ctrl+C to stop. <<<

IMU Time: 1772588843.936913 | Gyr(x,y,z): 0.0000, 0.0000, -0.1221 | Acc(x,y,z): -0.6251, 9.5597, -2.1920 | ...
```

---

## Configuration

Camera settings are defined in `optor_VISensor_Setups.txt`. The file specifies:

- **Mode selection** (1-12): Predefined combinations of camera, resolution, and frame rate
- **Exposure/Gain control**: Manual, auto, or hybrid modes
- **IMU serial port**: Default is `/dev/ttyUSB0`
- **IMU accelerometer bias calibration**: Per-axis offset values

Refer to the comments in the settings file for details on each parameter.

---

## Project Structure

```
.
├── CMakeLists.txt                  # Build configuration
├── optor_VISensor_Setups.txt       # Camera and IMU configuration
├── include/
│   ├── optorcam.h                  # Camera API declarations
│   ├── optorimu.h                  # IMU API declarations
│   └── optorusb.h                  # USB communication layer
└── src/
    ├── optor_test.cpp              # Example application (stereo display + IMU)
    ├── optorcam.cpp                # Camera capture and settings management
    ├── optorimu.cpp                # IMU data parsing and serial communication
    └── optorusb.cpp                # Cypress FX2 USB device enumeration
```

---

## Bug Fixes Over Official SDK

This version includes the following fixes applied to the original Optor SDK:

- **Configuration file parsing**: Added robust trimming of carriage return characters and trailing whitespace from settings file lines, preventing parsing failures when the file uses Windows-style line endings (CRLF).
- **Camera initialization**: Fixed a logic error where a missing camera (left or right) would prevent all capture threads from starting, even for the camera that was successfully detected. The SDK now starts capture threads for whichever cameras are available.

---

## License

This project is based on the open-source Optor VI Sensor SDK. See the [original repository](https://github.com/optor-vis/optor_vi-stereo-v1) for license details.
