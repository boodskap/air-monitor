# Air Monitor

A small box for the wall of a room that measures the air you breathe: fine dust, carbon dioxide (CO2), an index for smells and one for exhaust gas, temperature and humidity. It says when to open a window. You can print and build it yourself, or develop it further.

| Closed | Battery pack tipped out |
|---|---|
| ![The air monitor on a wall, cable downward, with the air openings at the bottom and the blue battery pack at the top](docs/images/closed.png) | ![The battery pack tipped out of the case](docs/images/pack_out.png) |

The case is 84 × 107 × 28 mm. It hangs with its cable downward.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!CAUTION]
> **This is not a safety alarm.** It does **not** detect carbon monoxide (CO), cooking gas or a fire, and a good reading does not mean that the air is safe. Near a gas geyser, a stove, a heater, burning charcoal or a generator, use certified alarms and proper ventilation. The sensor's maker rules out its use as a safety device.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

## Who it is for

Offices, schools and coaching centres, hospitals' waiting rooms, hotels, shops, gyms, cinemas, call centres, libraries, laboratories' offices and homes: any dry indoor room where many people share the air, or where smoke and dust come in from outside.

**It must not be used for** machine protection, an emergency stop, control of a fume hood or an isolation room, exposure limits at work, or in place of a certified alarm. Reports are minutes apart and can get lost. Don't use it where gas, solvent vapour or dust can make an explosive mixture, or in a kitchen's steam, a bathroom or outdoors.

## What it does

- **Measures seven things** with one sensor, a Sensirion SEN66, all the time.
- **Reports every five minutes,** and at once when the room gets stuffy, when the power fails, and when the sensor needs checking.
- **Says "open a window"** when the CO2 passes a limit that you choose, and again when the air is better.
- **Goes on in a power cut,** for about ten hours by calculation. It runs from a USB phone charger.
- **Leaves out what it does not know.** Numbers from the time when the sensor still warms up or learns are not sent, and an old number is never sent as a new one.
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform, or to a LoRaWAN gateway. You can switch later without opening it.

```mermaid
flowchart LR
  A[Air in the room] --> C[Air monitor]
  P[USB charger] --> C
  C -- LoRa --> R[Home receiver]
  C -. or LoRaWAN .-> G[Gateway and network server]
  R -- home Wi-Fi --> S[Boodskap]
  G --> S
```

## How it fits together

![Cutaway of the air monitor on a wall: battery at the top, radio and supply in the middle, air sensor at the bottom](docs/images/cutaway.png)

![Exploded view of the air monitor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model and show the hand-wired version. Small details on the bought boards are simplified. Wires, screws, the antenna and the battery contacts are not drawn.

The sensor has a small fan. It takes air in at one end and blows it out at the other. A foam seal between the sensor and the lid keeps the fresh air, the used air and the warm air of the case apart, as [Sensirion's design guide](https://sensirion.com/products/catalog/SEN66) asks. The sensor sits at the bottom, below everything that gets warm.

## What the numbers mean

**CO2** shows how much of the air has already been breathed. Outdoor air has about 430 ppm.

| CO2 | Germany's [guide for indoor air](https://www.umweltbundesamt.de/sites/default/files/medien/4031/bilder/dateien/0_hygienic_guide_values_20220704_en.pdf) |
|---|---|
| below 1000 ppm | harmless |
| 1000 to 2000 ppm | elevated: air the room more |
| above 2000 ppm | unacceptable: ventilation has to improve |

The warning comes above 1000 ppm and ends below 800 ppm, so that it does not flutter. It goes by the mean of a minute.

**Fine dust.** India's air quality index sorts the **mean of 24 hours** outdoors like this, in µg/m³ ([table](https://pmc.ncbi.nlm.nih.gov/articles/PMC7397983/table/table-1)):

| | Good | Satisfactory | Moderate | Poor | Very poor | Severe |
|---|---|---|---|---|---|---|
| PM2.5 | 0–30 | 31–60 | 61–90 | 91–120 | 121–250 | above 250 |
| PM10 | 0–50 | 51–100 | 101–250 | 251–350 | 351–430 | above 430 |

When the air outside is dusty or smoky, opening a window lowers the CO2 and raises the dust. The monitor's warning looks only at the CO2, so look at both.

**VOC index and NOx index** are not amounts of a gas. They run from 1 to 500 and compare the air with what is usual in this room. For VOC (smells, solvents, cooking, people) about 100 is usual, and for NOx (exhaust, gas flames) about 1. Higher means more than usual.

**How exact it is,** from the sensor's datasheet:

| Reading | Typical accuracy |
|---|---|
| PM2.5, up to 100 µg/m³ | ± (5 µg/m³ + 5 %) |
| PM10 | ± 25 µg/m³. It is worked out from smaller particles, so it is the weakest number |
| CO2, 400 to 1000 ppm | ± (50 ppm + 2.5 %) |
| Temperature, humidity | ± 0.45 °C, ± 4.5 % |

These hold for the bare sensor. In this case they have not been checked.

## Parts and cost

About **₹9,400** before delivery and partly before tax, if you have a spare phone charger and cable. Most of it is the sensor. Prices were in search results in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Sensirion **SEN66-SIN-T** air sensor ([DigiKey](https://www.digikey.in/en/products/detail/sensirion-ag/SEN66-SIN-T/25700945), or [Robu](https://robu.in/product/sensirion-sen66-sin-t-environmental-sensor-module-0-to-40000ppm-i2c/) for 9,995 with tax) | 6,723 |
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| Regulator MCP1826S-3302E/AB, 3.3 V, 1 A ([DigiKey](https://www.digikey.in/en/products/detail/microchip-technology/MCP1826S-3302E-AB/1635996)) | 123 |
| Cable with a JST GHR-06V-S plug: 6 pins, 1.25 mm apart. Buy it with the wires already fitted | 100 (est.) |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| 2 Schottky diodes 1N5819 ([Robocraze](https://robocraze.com/products/1n5819-diode-pack-of-5), pack of 5) | 9 |
| Resettable fuse, 750 mA hold current | 10 (est.) |
| Resistors: one 1 kΩ, two 10 kΩ. Capacitors: two 10 µF ceramic, one 100 µF 10 V | 30 (est.) |
| Screws, listed below | 60 (est.) |
| About 82 g of PETG filament | 100 (est.) |
| Closed-cell foam without smell, 3 mm and 1 mm. Wire, heat-shrink tube, tape, epoxy | 200 (est.) |
| USB phone charger with a BIS mark, 5 V and 1 A or more, and a USB-C cable with a straight plug | have one, or 250 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

| Screws | For |
|---|---|
| 3 × M2.5 × 8 mm, pan head | Pack cover |
| 4 × M2.5 × 8 mm, countersunk | Lid |
| 2 × wall screw 4 mm, pan head under 3.5 mm high, with plugs | Wall, behind the battery pack |
| 2 × wall screw 3.5 mm, countersunk, with plugs | Wall, inside the electronics bay |
| 3 × M2 × 5 mm, pan head. A longer one can come through the floor | Only with the circuit board |

**Buy the SEN66.** The SEN62, SEN65 and SEN68 have the same shape but no CO2 sensor, and the program does not fit them.

**Keep to the regulator, or one like it.** The sensor needs at least 3.15 V while the battery has 3.7 V, so the regulator may lose very little. An AMS1117 loses about 1 V and does not work here. More than 3.6 V can destroy the sensor.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board and the battery cell before you print. Their sellers do not state every size. If yours differ, change `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm. Do not press in a larger one. The cable's slot is 4.2 mm wide: change `cable_d` for a thicker one. The plug's body must be wider than the slot.

Use **PETG** with 4 walls and 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. PLA gets soft beside a battery charger. We advise against ASA and ABS here, because their smell can disturb the VOC reading. Let the printed parts air for some days before the sensor goes in.

| One each, from [`hardware/stl`](hardware/stl) | Infill |
|---|---|
| `case.stl` | 25 % |
| `lid.stl`, `pack_shell.stl` | 30 % |
| `pack_cover.stl` | 60 % |

[`air_monitor_plate.3mf`](hardware/air_monitor_plate.3mf) holds all four with these settings. [`air_monitor.step`](hardware/air_monitor.step) is for changing them in a CAD program. Cut the foam seal by the paper pattern [`foam_seal.pdf`](hardware/foam_seal.pdf) or [`foam_seal.dxf`](hardware/foam_seal.dxf).

### How strong it should be

These are **computer estimates, not tests of a real print**, for PETG at 40 °C, with all four wall screws in. A factor of 2 means that the part should break at twice the load. We aimed for at least that.

| Load | Factor |
|---|---|
| 20 N (about 2 kg) pulling the lid off the case | 5.9 |
| 50 N (about 5 kg) downward on the cable | 4.0 |
| 30 N on the case at the cable, away from the wall | 2.9 |
| 4 N, more than the unit weighs, for ten years | 2.4 |
| 20 N on the battery pack: the case at its latch, the catch, the tabs, the cover | 2.8, about 2.2, 2.4, 2.5 |

A poor print, whose layers hold badly together, could break at **less than the load itself** in some of these cases. Screws, wall plugs, glue, falls and wear were not simulated. Print one battery pack first and try its latch.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

Also as a [PDF to print](docs/wiring_diagram.pdf).

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| Phone charger's cable | XIAO's own USB-C socket |
| 1 kΩ resistor | Between its 5V and GND |
| Its 5V, and battery pack + | Each through its own 1N5819, stripe away from it, to the 750 mA fuse |
| Fuse | Regulator VIN |
| 10 µF | Between regulator VIN and GND |
| 10 µF, and 100 µF with its stripe to GND | Between regulator VOUT and GND |
| Regulator VOUT, GND | Sensor pin 1 (VDD), pin 2 (GND) |
| XIAO D7 | Sensor pin 3 (SDA) |
| XIAO D6 | Sensor pin 4 (SCL) |
| Two 10 kΩ resistors | From SDA and from SCL to regulator VOUT |

The two diodes pass on whichever voltage is higher, so the battery takes over at once in a power cut. The 1 kΩ resistor drains an idle charger, so that a power cut is noticed. The sensor's fan takes up to 350 mA for a moment, which is why it has its own regulator and does not hang on the XIAO's 3V3 pin.

Pins 5 and 6 of the sensor stay empty. Count the pins from the mark in Sensirion's drawing, because the wire colours of ready cables differ. Compare the regulator's legs with its datasheet: from the front, the MCP1826S has VIN, GND, VOUT. Keep the sensor's cable under 10 cm.

Leave the XIAO's D0 to D5 and D8 to D10 free. The radio board uses them. If you ever connect something to D0, cut that pin between the two boards first, because the radio board has a resistor and a button on it.

## Circuit board

The pictures of the board are [at the top of this page](#air-monitor).

The board replaces the wiring above. The two radio boards and the air sensor are the same bought ones, and the program does not change. You can still build the monitor with wires instead.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/air_monitor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**What is different from the wiring:** a transistor protects the electronics from a battery that is connected the wrong way round. Check the polarity with a meter all the same. The regulator is the flat form of the same type, MCP1826S-3302E/DB.

| File in [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| [`fabrication/air_monitor_gerbers.zip`](hardware/pcb/fabrication/air_monitor_gerbers.zip) | The board maker. Order 2 layers, 1.6 mm, lead-free finish |
| [`air_monitor_parts_list.csv`](hardware/pcb/fabrication/air_monitor_parts_list.csv), [`air_monitor_placement.csv`](hardware/pcb/fabrication/air_monitor_placement.csv) | Having the small parts fitted. Fill in the shop's part numbers, and check the direction of each part in the maker's preview |
| [`air_monitor_schematic.pdf`](hardware/pcb/fabrication/air_monitor_schematic.pdf), [`air_monitor_assembly_drawing.pdf`](hardware/pcb/fabrication/air_monitor_assembly_drawing.pdf) | Building and reviewing |
| `air_monitor.kicad_pro` | Changing it in KiCad 9 |

| Plug | Goes to |
|---|---|
| `BATTERY`, JST PH with 2 pins: +, − | The contacts in the case's tower |
| `AIR SENSOR`, JST XH with 4 pins: 3V3, G, SDA, SCL | Pins 1, 2, 3 and 4 of the air sensor |

To put it together:

1. Solder the small parts, or have the board maker do it. F1, the fuse, is missing in the pictures. Then solder the two sockets and the 100 µF capacitor, with its stripe away from the + mark.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on, with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and the two wires, and cut everything under the board to 2 mm or less.
3. Solder two 1 × 7 pin rows for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The other way round, the supply is on the wrong pins. Fit the antenna.
4. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined, and neither are 3V3 and G at the `AIR SENSOR` plug.
5. With the battery and the sensor unplugged, power it from USB. Measure 3.2 to 3.4 V between 3V3 and G at the `AIR SENSOR` plug, and load the program. Only then plug in the sensor, with the power off.
6. Check the battery's polarity with a meter, and plug it in without USB. Whenever you connect both, connect the battery first.
7. Fasten the board to the three posts in the case with M2 × 5 mm screws. Do all soldering before the battery goes into the case.

Measure your radio boards before you order. We assumed 8.5 mm for the LoRa board's sockets and 1.2 mm for the thickness of both boards.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**. The air sensor needs no library.
3. Open [`firmware/air_monitor`](firmware/air_monitor), choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found. If the program ever stops, a safety timer starts the chip again after 15 minutes.

## Putting it together

![Inside of the case: battery pack at the top, radio and supply board in the middle, air sensor at the bottom with the cable beside it](docs/images/inside.png)

**Handle the air sensor with care.** Keep it in its own bag until step 6. No solvents, alcohol, sprays or fresh glue near it, no pink or blue antistatic bags, and don't open it: there is a laser inside. If it falls from more than 1 m, its maker says not to use it any more.

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
2. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, and do not solder onto the cell itself.
3. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover, and charge the pack through its own USB-C socket until its light shows that it is full.
4. **Let all glue cure and air for a few days.** The sensor remembers fumes.
5. Screw the empty case to the wall with all four screws, cable slot downward: two behind the pack's place and two in the electronics bay. Then put in the electronics. With the circuit board, screw it to its three posts. Without it, tape the radio to the floor with its USB socket toward the cable slot, and tape the supply board on 3 mm of foam that doesn't conduct. Lay the LoRa antenna flat along a side wall, away from the battery.
6. Lay 1 mm foam on the floor between the low fences. With the power off, plug the cable into the sensor and lay it in, openings toward you, with the fan on the side of the USB cable.
7. Plug the charger's cable into the XIAO and lay it into its slot, so that the plug's body rests against the block. If the plug is too short to reach it, put a cable tie tightly round the cable just inside the block.
8. Lay the foam seal on the sensor, the rectangle over the two small openings and the circle over the fan. No glue. Screw on the lid. It has to press the foam all around.
9. Put the pack's two tabs into the slots and press the other end down until it clicks.
10. Pull at the case, the pack and the cable, each about as hard as you would lift a 1-litre bottle of water. Nothing may crack, bend or come loose.

## Where to put it

- On a wall at about the height of your face when you sit or stand, 1 to 2 m from the floor, in the middle of the room's life.
- With the cable downward, so that the warmth of the electronics rises away from the sensor. Not lying on its back with the openings up, where dust falls in.
- Away from the sun, the AC's air stream, a fan, an open window, a stove, a perfume dispenser and a place where people breathe on it.
- Keep 2 cm free around it, and never cover the slots.
- Not over a bed or a cot, and out of the reach of small children. Its cable is a trip and pull hazard, so clip it to the wall.

## Check it

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The monitor has its own card there.
2. The first report holds only `mains_on` and `sensor_fault`. Dust, CO2, temperature and humidity follow about two minutes later.
3. `voc_index` comes after an hour and `nox_index` after six. The sensor needs that time to learn what is usual.
4. Put it at an open window for 20 minutes, not in the sun. The CO2 should come down to between 350 and 550 ppm.
5. Close yourself in with it for an hour. The CO2 should rise.
6. Pull out the charger with the battery in place. Within some seconds `mains_on` turns to 0, and the readings go on.

If `sensor_fault` appears after about a minute, check the sensor's four wires and the 3.3 V. If it stays although the numbers come, a part inside the sensor reports an error, and that part's readings are left out.

> [!NOTE]
> **The CO2 reading needs fresh air to stay right.** The sensor takes the lowest CO2 of the week for outdoor air. So air the room well at least once a week, and give it two days in the beginning. In a room that never gets fresh air, the reading drifts too low, and the warning then comes too late.

## What it reports

It reports every five minutes, and at once when `stuffy`, `mains_on` or `sensor_fault` changes:

| Name | Meaning |
|---|---|
| `pm2_5`, `pm10` | fine dust in µg/m³, the mean since the last report |
| `co2_ppm` | carbon dioxide, the mean of the last whole minute |
| `voc_index`, `nox_index` | 1 to 500, compared with what is usual here |
| `temperature_c`, `humidity_percent` | of the air |
| `stuffy` | 1: open a window |
| `mains_on` | whether the charger gives power |
| `sensor_fault` | no good answer from the sensor for a minute, or it reports an error in two minutes running |
| `battery_mv`, `battery_low`, `charging` | its battery |

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 300 | Time between reports |
| `co2_high_ppm` | 1000 | `stuffy` begins above this |
| `height_m` | 0 | Height above the sea. **Set it:** in Bengaluru (about 920 m) CO2 would otherwise read roughly a tenth too low |
| `offset` | 0 | Added to the temperature, in tenths of a degree. The humidity is corrected to match |

Change these on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO to a computer, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. A new height starts the sensor afresh, so the two indexes are left out again for a while.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"period_s": 900}`. `{"link": "receiver"}` goes back to the home receiver.

## Battery

The sensor takes about 90 mA all the time, so this is not a product for battery alone. In a power cut the battery should last **about ten hours** by calculation: about 105 mA for everything, from the three quarters of 1500 usable mAh that can be used before the voltage gets too low for the sensor. An ageing cell gives less. This is not measured. The receiver and your router need power of their own to pass anything on during that time.

Below 3.65 V the program stops the sensor, because its readings could be wrong. The reports then go on once an hour without readings, with `mains_on` at 0. It starts again when the power is back.

The XIAO recharges the pack with about 100 mA and gives up after 10 hours, which may not fill an empty one. After a long power cut, charge the pack through its own USB-C socket. Press the latch at the pack's end toward the pack and tip that end out. Hold the pack while you do it. Take the pack out when the monitor is stored or stays without power for more than a day.

> [!WARNING]
> - Charge the pack where you can see it, on a hard surface and at room temperature, not on a bed. Its charger board gets warm, so keep the slots open.
> - The pack stays on a charger all the time. Look at it every few months. If it bulges or its cover no longer sits flat, stop using it.
> - Do not use a swollen, dented or unprotected cell.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Care

Wipe the case with a dry cloth. No sprays or cleaning agents near the openings, and don't blow compressed air into them. Once a year, look for dust in the slots of the lid and remove it with a soft brush, with the power off. Sensirion states a life of ten years or more for the sensor in normal indoor air.

## Privacy

CO2 shows when a room is used and roughly by how many people. Tell the people who use the room. Readings to the home receiver are signed, so they cannot be forged without your key, but they are **not encrypted**. LoRaWAN encrypts them.

## Radio rules

The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the air monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 225 x 145 x 85 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

It is meant as a starting point that a company can take further.

- **Test first:** all readings beside reference instruments, in this case and not only for the bare sensor. Then the seal between fresh and used air, how much the electronics warm the sensor, the backup time, the supply's ripple at the sensor (its datasheet has limits), the radio's range, and how much the printed parts, screws and the wall really hold.
- **Change the hardware:** one circuit board with its own certified radio module in place of the two bought boards. A charger made for standby use, with a temperature sensor on the cell. An injection-moulded case in a flame-retardant plastic that does not give off fumes, such as UL 94 V-0, and a moulded seal.
- **Change the program:** update over the radio, encryption on the home link, a key of its own for every unit, and storing readings while the receiver is away.
- **Look into:** WPC equipment type approval for the radio, IEC 62368-1, electromagnetic compatibility, BIS registration for the cell (IS 16046 Part 2) and the charger, UN 38.3 for shipping the cells, and the rules for battery and electronic waste. For claims under a building standard such as WELL or RESET Air, ask which monitors they accept. Rules change, so ask for the current list.

## What was checked

The program compiles and links for the XIAO nRF52840. Its logic was tested on a computer against a pretend sensor that follows the datasheet, with a wire off, damaged answers, a short loss of power, a failed part, power cuts and an empty battery. In the 3D model, no parts collide with the unit closed. The strength of the parts was simulated on a computer. The circuit board passes KiCad's electrical and design rule checks and fits into the model of the case, but nobody has reviewed, made or tested it. Commands, sizes and limits of the sensor come from Sensirion's datasheet, version 1.0 of October 2026, not from a real one. Screw heads, wires and the sensor's plug are not in the model.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/air_monitor`](firmware/air_monitor) | The program. `air_monitor.ino`, `air_logic.h` and `sen66.h` are about the air. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the pattern of the foam seal, and the source of the 3D model in `source`, with its strength tests. The circuit board is in `pcb`: `board.py` describes it, and the tool that turns it into the KiCad files is not in this repository |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
