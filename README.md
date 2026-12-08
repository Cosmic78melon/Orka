
# Orka - Your **Friendly** Desk Bot

## What does this small deskbot do??
![Orka Picture One](./Assets/Demos/orka%207.jpg)
![Orka Picture One](./Assets/Demos/orka%201.jpg)
- This is actually a friendly deskbot that has **10+ emotional state** and it changes based on it's mode and also at random.
- Tells you current **Time**.
- Works as a Productive **Promodoro Timer**.
- Also can tell you current **Weather Forcast**.

## What tech stack were actually used
- Languages used are: C/C++.
- Program used are: Arduino IDE/ mochi kitiot.
- Framework used are: 
    - Adafruit gfx
    - Adafruit ssd1306 
    - Arduino json
    - WiFi 
    - WiFi client secure 
    - http client 
    - driver 
    - gpio.h
    - Preferences (for saving the data permenetly) 
    - time
    - wire.

## How difficult it is was
- ### Software:
    - This is actually very difficult because it was my first major esp32 project. Creating Interfaces was not the difficult part the difficult part was actually syncing all things together. Wifi Interfaces worked completly fine at first but then when I added multple page it broke. and I can't forget the **Button** 😣😣😣 Button debounce were pain in the a*s it took me 3 days to fix it. Then I moved on I in first use **IrisOled** But it is not that good so now I use mochi kitiots dasai mochi and now it look very cool 😎. and there were many difficult part involved such as *mochi kitiot uses or gate and memory buffer for animation, touch sensor misfires, animations get corrupted and it makes Promodoro Timer corrupted, My Esp32 got blocked for connecting and disconnecting WiFi multiple times a minutes and many more*.
- ### Hardware:
    - Hardware was very simple I had an **Esp32 devkit v1** I just have to connect the **Buttons** with the gpio pins in esp32 and add a capacitor for less debounce and for Screen I chose black and white **0.96" inch 128x64 oled Screen** connected power, gnd, scl, sda with gpio pins of Esp32 and also added a **Touch sensor, passive buzzer**. Connected everything with wire added some capacitor for safety and that's all.

## How to run the project? aka: ***Installation Guide***
This is actually simple just clone my project and use my diagram **(will be added in future)** to connect all you components and download all the libraries that are listed.

Clone The Project:

    git clone https://github.com/Cosmic78melon/Orka.git

## Disclosure in How much AI has been Used
    1. Understanding unfamiliar ESP32/ESP-IDF functions.
    2. For Debugging and troubleshooting.
    3. To get which libraries to use.
    4. For understanding example codes in documentations.

## The Finale: **Why I made this project**
- There is a company called Xenon industries and I saw there mini deskbot called pikobot and I thought what if I make one for myself that has similar or more features but much it would be made using what I actually have 