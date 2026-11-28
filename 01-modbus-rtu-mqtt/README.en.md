# Recipe 01. Modbus RTU → MQTT gateway

*Русская версия: [README.md](README.md)*

The controller polls devices on an RS-485 line over Modbus RTU and publishes the values to an MQTT broker. Energy meters, thermostats, drives and other Modbus devices show up in SCADA, Home Assistant, Node-RED or a cloud service without a separate computer on site. Setpoints can be written back over MQTT (TIDE variant).

No custom PCB is involved: the device is a Tibbo Project System board with plug-in Tibbit modules in a TPB2 enclosure. A step-by-step walkthrough of how an AI agent builds this recipe is at [tibbo.ru/en/ai-device](https://tibbo.ru/en/ai-device).

| | |
|---|---|
| Board | Tibbo TPP2(G2) in a TPB2 enclosure |
| Interfaces | RS-485 (Modbus RTU, master), Ethernet (MQTT 3.1.1) |
| Power | 12 V DC (Tibbit #09) |
| Firmware | Tibbo BASIC, TIDE, libraries 2_01_05 |
| Verification | Builds in TIDE (libraries 2_01_05) with no errors or warnings. The AppBlocks variant 1.2.0 builds with the Tibbo compiler with no errors; it was not reopened in the editor after the last edit. Tested on Scancode hardware |
| License | MIT |

## What is in the folder

| File | What it is |
|---|---|
| `tide/` | TIDE project. Settings are in `config.tbh` and `config.tbs` |
| `appblocks/recipe01_modbus_mqtt_appblocks.json` | AppBlocks variant (Import button on app.appblocks.io) |
| `bom.csv` | Bill of materials (links to the tibbo.ru catalog) |
| `board.svg`, `board.png` | Tibbit socket layout and power budget |

## Kit

| Qty | Item | Socket |
|---|---|---|
| 1 | TPP2(G2) board | - |
| 1 | TPB2 enclosure | - |
| 1 | Tibbit #05 - RS-485 port | S1 |
| 1 | Tibbit #21 - 4 terminals (RS-485 line) | S2 |
| 1 | Tibbit #09 - 5 V power supply from 9-18 V | S11 |
| 1 | Tibbit #18 - power jack and 2 terminals | S12 |
| 1 | 12 V DC power adapter, 0.5 A or more (not a Tibbo product) | - |

The +5 V load is about 205 mA against a 700 mA supply (29%). Four M sockets stay free for inputs, relays or more RS-485 ports (S3, S5 and S7 have serial ports).

**Why TPP2(G2).** It is the most affordable board that does the job: the CPU and memory are the same as on TPP3(G2), it only has fewer sockets. TPP3(G2) with a TPB3 enclosure costs more and is only needed if the gateway gets more modules than fit on TPP2.

![Layout](board.png)

**Power: 12 V.** Tibbit #09 (9-18 V input) with connector #18 is the cheapest way to power the board. If the cabinet only has 24 V, replace #09 with Tibbit #33 (8-60 V input) and keep connector #18 in S12: the AppBlocks editor approves this pair. #33 costs more but needs no separate 12 V adapter. Never connect #09 to 24 V.

## Assembly

1. Insert the Tibbits into the sockets as listed. The key on the Tibbit housing matches the socket key.
2. Connect the RS-485 line to the #21 terminals in socket S2: A(+), B(-) and common. Check the terminal assignment against the [Tibbit #05 description](https://docs.tibbo.com/tibbit_05). If the line does not work, swap A and B: device makers label them differently.
3. Tibbit #05 revision B (round "B" sticker) already has a 120 Ω terminator. If the controller is not at the end of the line, check the circuit in the documentation.
4. Apply 12 V to connector #18 in socket S12 (jack or terminals, not both), connect Ethernet.

## Configuration

Everything site-specific is in two files:

- `config.tbh` - network (DHCP or static address), broker address, login, topic root, RS-485 baud rate and parity, polling period.
- `config.tbs` - the list of polling points:

```basic
'point_add(device address, function, register, type, divider, "name", writable)
point_add(1, 4, 0, PT_F32, 1, "meter1/voltage", NO)
point_add(2, 3, 0, PT_S16, 10, "room/temperature", NO)
point_add(2, 3, 10, PT_U16, 10, "room/setpoint", YES)
```

- function `3` - holding registers, `4` - input registers;
- register - zero-based number (40001 in the device manual → `0`);
- types: `PT_U16`, `PT_S16` (one register), `PT_U32`, `PT_S32`, `PT_F32` (two registers, high word first);
- divider: 10 turns 235 into 23.5;
- `YES` in the last field allows writes from MQTT (only `PT_U16`/`PT_S16`, function 3).

## MQTT topics

`<id>` is the controller MAC address in hex, for example `002477517F17`.

| Topic | Direction | Payload |
|---|---|---|
| `tibbo/<id>/<point name>` | controller → broker | value, for example `23.5` |
| `tibbo/<id>/<point name>/set` | broker → controller | new value to write (function 6) |
| `tibbo/<id>/status` | controller → broker | `online ok=6 err=0` after each polling cycle |

Check with any MQTT client:

```
mosquitto_sub -h 192.168.1.10 -t 'tibbo/#' -v
mosquitto_pub -h 192.168.1.10 -t 'tibbo/002477517F17/room/setpoint/set' -m 22.5
```

## Uploading the firmware

1. Install [TIDE](https://tibbo.com/downloads.html) and open `tide/modbus_mqtt_gateway.tpr`.
2. Edit `config.tbh` and `config.tbs`, press F7 (build).
3. Select the controller in Device Explorer and press F5: the firmware uploads and starts in debug mode. For use on site, switch the build to Release and upload again.

## LEDs

| LED | Meaning |
|---|---|
| Green blinking | no connection to the broker |
| Green on | broker connected |
| Red flash | a device did not reply or replied with an error |

The TIDE Output window (debug build) shows the IP address, the broker connection and polling errors.

## Troubleshooting

| Symptom | What to check |
|---|---|
| All points with error 255 | A and B swapped; baud rate or parity mismatch; wrong device address |
| Error 254 | Line noise: use shielded twisted pair, terminators at both ends of the line |
| Error 2 or 3 | The device does not support this register or function - check its register map |
| Green keeps blinking | Broker address, port 1883 open, login and password; broker on the same network |
| Odd F32 values | The device sends the low word first - pick the adjacent register or ask Claude to add a word-swapped type |

## AppBlocks variant

`appblocks/recipe01_modbus_mqtt_appblocks.json` is Tibbo's official ModbusMQTTGateway example moved to TiOS and the TPP2(G2) board with the same Tibbits. Devices and registers are set in the device's web console (DEVICES table), values are written to the table and published to MQTT on a timer.

How it differs from the TIDE variant:

- reads one 16-bit register per point: an integer multiplied by the factor from the table. Two-register values (float and 32-bit counters, as on energy meters) are read only by the TIDE variant;
- no writes from MQTT to the device, values are only published;
- the topic is `<prefix>/<name from the table>`, the prefix is the MQTT Publish Topic Prefix setting. There is no `status` topic;
- polling every 5 s, publishing every 30 s; both periods are web console settings;
- broker address, login and password are set in the web console (MQTT group), not in a settings file.

Open app.appblocks.io → Import → choose the file, check the Problems tab and press Run.

## Changing the recipe with an AI agent

With the [Tibbo skills for AI agents](https://github.com/SCANCODE-IOT/tibbo-ai-skills) you can change the project in plain words:

- "Add a second RS-485 port to recipe 01 on Tibbit #05 in socket S5 and poll devices 10-20 on it."
- "Publish all values as one JSON message once a minute."
- "Add a TLS connection to the broker" (needs a TPP2(G3) board).

The skill picks the Tibbits, checks the power budget and writes code that fits this project structure.

## Version history

- **1.2.0** (2026-11-13) - AppBlocks variant: the default address comes from DHCP, gateway 192.168.1.1, empty MQTT password (Tibbo template values before). The README lists how the AppBlocks variant differs from TIDE.

---
Recipe by Scancode, official Tibbo Technology distributor. Questions: iot@scancode.ru
