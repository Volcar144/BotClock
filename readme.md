#  BotClock

## The alarm clock that has nothing to do with bots



BotClock is a polished alarm clock that runs on an XIAO Seed esp32 that has manual setup and can connect to wifi. It has a hotspot setup page to set up initial wifi connection before syncing time with NTP.



Preview of hotspot page:

| Mobile | Desktop |
| :---: | :---: |
| ![BotClock Wi-Fi setup on mobile](images/Botclock-Setup-Mobile.png) | ![BotClock Wi-Fi setup on desktop](images/Botclock-Setup-Desktop.png) |

The cad model for it is an easily assemble-able case that has a slight slanted front and an insert for the screen, as well as mounting holes for the pcb.
![BotClock case with the display off and four blank keys](images/BotClock-Render.png)

The editable Onshape models are in [Chassis and deck](https://cad.onshape.com/documents/97074348848d652e6fb0fee7/w/c8703b0f72ee0ca35e9f3865/e/71b026af2899c0eb44265cf3) and [Rear panel](https://cad.onshape.com/documents/97074348848d652e6fb0fee7/w/c8703b0f72ee0ca35e9f3865/e/0b73e66e53de0571c29ee2be). Some sketches use imported 2D profiles and are not fully constrained.

- [Full assembly STEP](CAD/Botclock.step) includes the case, PCB, display and four keycap clearance models.
- [Print files](CAD/STL) include the chassis, key deck and rear panel in print orientation.
- [Bill of materials](BOM.csv) lists parts, quantities and suppliers.

![BotClock case assembled and opened to show the PCB and removable panels](images/Botclock-Case.png)

## Button controls

The buttons handling works by assigning buttons different actions with long press/short press and in different modes

The buttons run from **SW1** on the left to **SW4** on the right. For a long press, hold the button for at least **800 ms** and release it.

| Mode | SW1 | SW2 | SW3 | SW4 |
| --- | --- | --- | --- | --- |
| Clock (tap) | Edit alarm | — | — | Turn alarm on or off |
| Clock (long press) | Set date and time | — | Open Wi-Fi setup if no network is saved | Show device information |
| Edit alarm (tap) | Cancel the current field | Decrease | Increase | Save hours and move to minutes, then save minutes and exit |
| Set date and time (tap) | Cancel all changes | Decrease | Increase | Advance to the next field or save after minutes |
| Alarm ringing (press) | Snooze for 9 minutes | Snooze for 9 minutes | Snooze for 9 minutes | Dismiss for today |
| Device information (press) | Close | Close | Close | Close |

**Reset Wi-Fi** by holding **SW2 + SW3** together for **5 seconds**, then releasing them. This clears saved Wi-Fi credentials and restarts BotClock. Your alarm settings are preserved.

Wifi and alarms are persisted by using the persistance library with flash memory.


AI Disclosure:
I used AI to render my 3d model nicely and to help debug some compilation errors

Codex also helped check the digital assembly for interference