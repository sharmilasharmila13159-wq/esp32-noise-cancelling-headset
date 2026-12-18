\# ESP32 Noise-Cancelling Communication Headset



An ESP32-based headset that cleans up microphone audio in real time using digital signal processing, so speech is clearer in noisy places.



\## Hardware

\- ESP32 development board

\- INMP441 I2S microphone

\- MAX98357A I2S amplifier and speaker

\- Pins: BCLK 32, WS 25, mic data 33, amp data 26



\## How it works

The ESP32 reads audio from the I2S microphone at 16 kHz. A high-pass filter removes low-frequency rumble. The code then tracks the background noise level and uses a smoothed noise gate to reduce the volume when only background noise is present, while letting speech through. The processed audio is sent to the amplifier.



\## Setup

1\. Install the ESP32 board package (version 2.0.x) in the Arduino IDE.

2\. Open `headset.ino` and connect the modules as listed above.

3\. Select your ESP32 board and port, then upload.



\## Demo



