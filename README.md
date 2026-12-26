# Weather Station

A solar weather station that you can print and build yourself. It measures wind speed, gusts, wind direction, rain, air temperature, humidity and air pressure. It sends them by LoRa to a [home receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway, and the receiver can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform.

![The weather station: a cup rotor and a solar case on the left, a wind vane in the middle, and a rain funnel with an air shield under it on the right, all on a frame of steel pipe](docs/images/hero.png)

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).
>
> Have someone qualified check the mounting before you put it up. **Never mount it above a place where people walk, sit or park, and never near a power line.**

## What it does

- **Wind speed** over about ten minutes, the **strongest gust** of about three seconds, and the **wind direction**.
- **Rain** of the last 24 hours, how hard it rains now, and a running total, in steps of about 0.2 mm.
- **Air temperature and humidity** in a shield that keeps off sun and rain, and **air pressure**.
- **Tells you early.** The first rain after a dry hour, and gusts of 50 km/h or more, are sent at once.
- **Runs on sunlight.** A 500 mAh battery and a small solar panel are enough by our estimate.
- **Notices faults.** A rotor that does not turn, a missing sensor or a short circuit shows as `sensor_fault`.
- **Two ways to send.** The [LoRa Receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway. You can switch later without opening the case.

It joins our [wind meter](https://github.com/boodskap/wind-meter), [rain gauge](https://github.com/boodskap/rain-gauge) and the air shield of the [balcony sensor](https://github.com/boodskap/balcony-sensor). The rotor, funnel, bucket and shield are the same prints.

```mermaid
flowchart LR
  W[Rotor] -- switch --> A[Solar case]
  V[Vane and compass chip] --> A
  F[Rain bucket] -- switch --> A
  T[Air sensor in its shield] --> A
  A -- LoRa --> R[Home receiver]
  A -. or LoRaWAN .-> G[Gateway and network server]
  R --> D[Display and web page]
  R -- home Wi-Fi --> S[Boodskap]
  G --> S
```

## Contents

[How it fits together](#how-it-fits-together) · [How it works](#how-it-works) · [If a part breaks](#if-a-part-breaks-or-comes-loose) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Where to put it](#where-to-put-it) · [Calibration](#calibration) · [Setting it up](#setting-it-up) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery-life) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the weather station with its parts named](docs/images/cutaway.png)

![Exploded view of the weather station with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. The pole is drawn short, the bought boards are simplified, and cables, small screws and the wire ropes are left out.

## How it works

**Wind speed.** The three cups turn the rotor, and a magnet in it closes a sealed switch once a turn. We start with 1300 mm of wind for each turn, which is a guess until you [calibrate](#calibration) it.

**Wind direction.** The vane turns a bolt in two ball bearings. A small magnet sits under the bolt, and a compass chip 23 mm below it feels which way the magnet points. Nothing rubs, so there is no contact to wear out.

![Section through the vane mast: bearings, magnet and compass chip](docs/images/inside.png)

The pipes disturb the compass chip, so the program first learns the circle of readings that the magnet makes. **Turn the vane once all the way round by hand after switching on.** Until it knows the circle, it sends no direction. In a calm it sends none either, because the vane then points anywhere.

**Rain.** A bucket under the funnel tips over at about every 0.2 mm of rain, and a magnet on it moves a second switch.

**Two switches, one pin.** The radio leaves only three pins free. Two go to the sensor boards, so both switches share the third. The rotor's switch makes a short dip on it, and the bucket's switch changes the level between the dips. The program tells them apart. We checked this in a simulation of the circuit, not on a real one.

**Pressure.** The sensor sits in the case. Set the height of your place, and the station works out the pressure at sea level, as in weather reports.

## If a part breaks or comes loose

A part that comes off at height can hurt somebody. These features are meant to make that less likely. None has been tried on a real unit.

| What could happen | What is meant to prevent it |
|---|---|
| The rotor or the vane lifts off or drops | Each turns in two bearings that sit against shoulders in the mast, one facing up and one facing down. Both nuts on each bolt are locking nuts |
| A plate or a pole socket breaks | A steel wire rope runs through both ends of each plate and round the pipe frame. It holds the plates and what is screwed to them, **not the rotor, the vane or the shield** |
| A pipe turns in its thread | An M4 bolt goes right through every joint |
| The rotor comes off or jams | `sensor_fault` after about half an hour in wind, or up to three days in a calm. The program cannot see that a vane has lost its tail |

Look at the whole station after every storm, and take it down once a year. Check for cracks, white marks, rust, and play in the bearings. Fit a new printed rotor and vane when in doubt, and every two years in any case. That interval is our guess, not a tested life.

**Keep people out of the area under it.** A loose piece in strong wind can fly well to the side.

## Parts and cost

The electronics cost about **₹2,840**, and the frame, printing and assembly about ₹3,600, so about **₹6,440** in all. Prices are before delivery, seen in December 2026, so check them before you order. Those marked "est." are our estimates. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves many sensors.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **2,841** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| GY-SHT31-D temperature and humidity board ([Probots](https://probots.co.in/gy-sht31-d-digital-temperature-humidity-sensor-module-i2c.html)). SHT30, 35, 40, 41 and 45 boards work too | 1 | 399 |
| GY-271 compass board (Probots, less elsewhere). The program finds out which chip it has: QMC5883L, QMC5883P or HMC5883L | 1 | 229 |
| GY-BMP280 air pressure board. A 3.3 V BME280 board works too | 1 | 80 (est.) |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell). Ask for one with the BIS mark (IS 16046) | 1 | 299 |
| Plug pair for the battery: JST SM, 2-pin, with wires ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Plug pairs of another type, such as JST XH: 2-pin for the panel, 6-pin for the mast | 1 each | 80 (est.) |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 1 | 3 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 1 | 15 |
| Reed switch, normally open, 2 × 14 mm glass ([ElectronicsComp](https://www.electronicscomp.com/white-reed-switch-y213-214mm-normal-open)). Buy a few, because the glass breaks easily | 2 | 28 |
| Neodymium magnet, disc 5 × 3 mm ([JustKraft](https://justkraft.com/product/5mm-round-neodymium-magnet---3mm-thick---powerful-rare-earth-n35-disc-magnet---1-piece-nm5x3)): rotor, vane, and two in the bucket | 4 | 20 |
| Resistors 47 Ω, 100 Ω (2), 1 kΩ, 100 kΩ, 470 kΩ, 1 MΩ. Capacitors 470 pF and 4.7 nF, ceramic, best C0G | | 30 (est.) |
| **Frame, printing and assembly** | | **3,600 (mostly est.)** |
| Ball bearings 625ZZ, 5 × 16 × 5 mm ([pack of 4](https://flipkart.com/rpi-shop-625zz-5mm-x-16mm-5mm-double-shielded-miniature-ball-bearing-3d-printers-robotics-diy-projects-pack-4-pcs-wheel-bearing/p/itmf582f1d55cccc)) | 4 | 290 |
| ASA filament, about 1,110 g, and PETG, about 30 g | | 1,150 |
| Galvanised steel pipe, 1 inch (33.7 mm outside, ordinary wall of about 3.2 mm), about 3 m, one cross, two elbows, wall clamps | | 1,200 |
| Stainless screws and bolts: [see below](#screws) | | 400 |
| Steel wire rope, 2 mm, about 3 m, with 4 clamps | | 200 |
| Outdoor cable: 4-wire about 2 m, 2-wire about 1.5 m, 6-wire about 40 cm. Glue-lined heat-shrink, cable ties, neutral-cure silicone, epoxy, foam tape, clear varnish | | 360 |

### Screws

| Screw | Qty | Where |
|---|---|---|
| **M2.5 × 14 mm**, pan head, self-tapping | 4 | Wind mast, from below the wind plate. **Shorter ones may pull out in a storm** |
| **M2.5 × 14 mm**, pan head, self-tapping | 3 | Tray to case base. Shorter ones hardly reach into the base |
| M2.5 × 10 mm, pan head, self-tapping | 4 | Case base, from below the wind plate. Longer ones would come through into the battery's space |
| M2.5 × 10 mm, pan head, self-tapping | 4 | Rain unit, from below the rain plate |
| M2.5 × 10 mm, pan head, self-tapping | 4 | Hood to case base |
| M2.5 × 10 mm, pan head, self-tapping | 3 | Funnel to rain unit |
| M2.5 × 12 mm countersunk, with plain nuts | 4 | Sunshade to hood, through the spacers |
| M3 × 20 mm | 2 | Stops under the bucket |
| M3 × 50 mm, with locking nuts | 4 | Air shield to rain plate |
| M4 × 30 mm countersunk, with locking nuts | 4 | Pole socket to the wind plate, 12 mm thick |
| M4 × 25 mm countersunk, with locking nuts | 4 | Pole socket to the rain plate, 10 mm thick |
| M4 × 50 mm, with locking nuts | 3 | Through both pole sockets and the vane mast, and the pipe |
| M4 × 60 mm, with locking nuts | 8 | Through the threaded pipe joints: four at the cross and two at each elbow. A thicker pole needs a longer one |
| M5 × 60 mm hex bolt, threaded all the way, with 2 locking nuts and 2 washers of 5.3 × 15 mm | 2 sets | Rotor and vane |
| M8 × 30 mm hex bolt, **stainless**, with locking nut and one washer | 1 | Balance weight on the vane's nose. Ordinary steel would disturb the compass more |
| Stainless rod, 2 mm, 44 mm long | 1 | Axle of the bucket |

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and by our check none needs supports. The six `all_printed_parts` 3MF files in [`hardware`](hardware) are ready-arranged plates for a 256 mm bed. [The STEP file](hardware/weather_station.step) is there for changes in CAD, and [`hardware/source`](hardware/source) has the design in text form.

| File | Copies | Material | |
|---|---|---|---|
| `rotor`, `vane` | 1 each | ASA | **Solid: 4 walls, 100% infill** |
| `mast`, `vane_mast` | 1 each | ASA | **Solid: 6 walls, 100% infill** |
| `wind_plate`, `rain_plate` | 1 each | ASA | **Solid: 6 walls, 100% infill.** The rain plate is 229 mm long |
| `pole_socket_print_2` | 2 | ASA | **Solid: 6 walls, 100% infill** |
| `funnel`, `rain_unit_base` | 1 each | ASA | 4 walls, 30% infill. The funnel prints rim down |
| `shield_cap_with_sensor_holder`, `shield_bottom` | 1 each | ASA, white | 3 walls, solid |
| `shield_ring_print_3` | 3 | ASA, white | 3 walls, solid |
| `case_base`, `tray`, `hood`, `sunshade`, `wire_sleeve` | 1 each | ASA | The solar case, shared with other sensors. 4 walls, 30% infill. White keeps the battery cooler |
| `spacer_print_4` | 4 | ASA | Solid |
| `bearing_spacer_print_2` | 2 | PETG | Solid. The length matters: 24.2 mm |
| `vane_magnet_holder`, `compass_tray` | 1 each | PETG | 4 walls. The holder solid, in 0.12 mm layers |
| `tipping_bucket`, `leaf_guard` | 1 each | PETG | Solid |

Use a 0.4 mm nozzle and 0.2 mm layers. Use dry ASA for the parts marked solid in bold, not PETG or PLA, which are weaker in the heat. Print in a closed printer, so that the layers bond well. **The hood must be this one, 38 mm high.** The older hood of the shared case is 3 mm lower, and the circuit board does not fit under it.

## Wiring

You can wire it by hand as here, or use the [circuit board](#circuit-board). The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

| From | To |
|---|---|
| Panel +, through its plug | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end, and 1N4733A zener, striped end |
| 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end, and panel − | GND |
| Battery + and −, through the plug | XIAO BAT+ and BAT− pads |
| Air pressure board VCC, GND, SCL, SDA | 3V3, GND, D6, D7 |
| 47 Ω | Between 3V3 and mast plug 1 |
| Mast plug 2 | GND |
| 100 Ω and 100 Ω | Between D6 and mast plug 3 (SCL), and between D7 and mast plug 4 (SDA) |
| 100 kΩ | Between 3V3 and D0 |
| 470 pF | Between D0 and GND |
| 470 kΩ | Between D0 and mast plug 5 (rain switch) |
| 1 kΩ, then 4.7 nF with 1 MΩ side by side | Between D0 and mast plug 6 (rotor switch) |
| **Outside:** compass board and air sensor board, side by side | Mast plug 1 (VCC or VIN), 2 (GND), 3 (SCL), 4 (SDA) |
| **Outside:** other wire of both switches | Mast plug 2 (GND) |

The switches work either way round. The three resistors toward the mast are there so that a crushed cable does not stop the radio. The radio board uses D1 to D5 and D8 to D10, so leave those free.

### Cut pin D0 before you join the boards

The Wio-SX1262 radio board has a 10 kΩ resistor from D0 to 3V3, and a small button from D0 to GND. With the pin connected, the program could not see the bucket's switch at all. We found this in Seeed's board files, not on real boards.

1. With the USB socket at the top, D0 is the first pin on the left. Cut that one pin of the XIAO flush with its black strip, so that it cannot enter the radio board. If the pin strip is not soldered yet, pull that pin out of it instead.
2. Solder the wire to D0 on the XIAO itself.
3. Join the two boards. With no battery, no USB and nothing else connected, measure between D0 and 3V3. **The meter must not show about 10 kΩ.** Once the 100 kΩ is fitted, about 100 kΩ is right. If it shows 9 or 10 kΩ, the pin still touches.

### Plugs

With plugs, all soldering is finished before the battery comes near. The battery's plug must be of another type than the other two, so that nothing else can go into it.

> [!CAUTION]
> **Check the battery's plus and minus with a meter before you plug it in.** JST plugs are sold with either wire order, and a wrong one can destroy the board and overheat the cell. If you must change a cell's plug, cut and solder **one wire at a time**, because the two bare ends must never touch.

## Circuit board

The pictures of the board are [at the top of this page](#weather-station).

The board replaces the wiring inside the case. The radio boards are the same bought ones, and the program does not change.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/weather_station_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

- **Files:** [`hardware/pcb`](hardware/pcb) is a KiCad 9 project. In [`fabrication`](hardware/pcb/fabrication) are the Gerber files, parts list, placement list, schematic and assembly drawing.
- **Order:** 2 layers, 1.6 mm, lead-free finish. The shop part numbers are left empty, so choose the parts and check their direction in the maker's preview.
- **What differs from the wiring:** D0 does not reach the radio board, so **no pin has to be cut**. A transistor guards against a reversed battery, and there are capacitors at the radio and at the mast's supply.
- **Surge protection:** two chips (U3 and U4, USBLC6-2SC6) sit right at the mast's plug, one for SCL and SDA and one for the two switches. They are meant to take static and the spikes that distant lightning puts on the cable. They do not help against a direct or near strike. The hand wiring does not have them.
- **Plugs:** `BATTERY` is JST PH, 2-pin. `SOLAR` is JST XH, 2-pin. `HEAT SW` is XH, 3-pin, and uses the outer two. `MAST` is XH, 6-pin, in the same order as the table above. The cell and the panel need these plugs in place of the ones in the parts list. The pressure board is soldered to the four holes marked `PRESSURE` with short wires.
- **In the case:** the board needs the 38 mm hood. The height of the radio boards is our estimate, so measure yours first.
  1. **Cut every soldered pin under the board to 2 mm or less, and stick insulating (Kapton) tape over the heads of the tray's three steel screws.** By our drawing the nearest pins pass only about 0.3 mm from two of them, and a touch could short the supply.
  2. Lay the board on 2.5 mm thick foam tape that does not conduct. No screws here, because the battery is right below.
  3. Stick a pad of soft foam, about 10 × 12 mm and **7 mm thick**, on the flat top of the LoRa board: between its two rows of pin tips, at the end away from its button. The closed hood then keeps the board down. The gap to the hood's roof is 5.7 mm in the 3D model. **Measure yours, and take foam 1 to 1.5 mm thicker.** Cable ties cannot hold this board.

**Building it**

1. Solder the small parts, or have the board maker do it, then the sockets.
2. Solder a short stiff wire to each BAT pad under the XIAO, straight down. Put the XIAO on with these wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them to 2 mm or less.
3. Solder two 1 × 7 pin rows for the radio board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Before the battery comes near, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it from USB first, without the battery, and load the program. Then unplug USB, check the battery's plus and minus with a meter, and plug the battery in.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/weather_station`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

## Assembly

> [!WARNING]
> **Keep the battery in another place until step 20.** Heat or a slipped iron can set a lithium cell on fire. All soldering comes first.

### Test every print by pulling it

A bad print can look good, and by our calculation a poor print of a rotor, vane, mast, plate or socket would break in a strong gust. Test these parts near the floor, wear eye protection and stand to the side, because a part may snap.

| Part | How to hold it | Pull |
|---|---|---|
| Rotor | By its M5 bolt and wide washers | Each cup straight outward with a padded hook against its outer wall, **36 kg** |
| Vane | By its M5 bolt and wide washers | Sideways at the middle of the tail fin, with a broad pad, **5 kg**, both ways |
| Wind mast, screwed to its plate | By the plate | Sideways at the upper bearing, **8.5 kg**, in four directions |
| Vane mast, bolted to its pipe | By the pipe | Sideways at the upper bearing, **7 kg**, in four directions |
| Rain plate with the rain base and funnel, on its socket and pipe | By the pipe | Sideways with a strap round the middle of the funnel, **10 kg**, in four directions |

Throw a part away if it cracks, creaks or shows white marks. The pulls are about three times our calculated gust load, to make up for heat and shaking, and more for the spinning rotor. Nobody has tried them on real parts yet, so test spare parts until they break before you rely on them.

### The rotor and its mast

1. Clean the two bearing seats. The bearings should go in with a firm push. If one drops in, print the mast again with a smaller seat (`bearing_d` in the design's source).
2. Solder about 50 cm of two-wire cable to a reed switch. Hold the wire with pliers between the glass and any bend, because the glass cracks easily. Insulate both ends. Lay the switch upright in the window near the top of the mast, with the cable going down inside.
3. Glue a magnet into the pocket under the rotor's skirt with epoxy, level with the plastic.
4. Push the bolt with one wide washer through the rotor from above. Add the second washer and one locking nut from below, and tighten until the hub is held firmly. Tighten it once more a day later, because the plastic settles.
5. Press the upper bearing into the mast and lower the bolt through it. From below, add the printed spacer, the lower bearing and the second locking nut, with an 8 mm socket on a long extension. Tighten only until the rotor is held and **still spins freely**, with a barely felt play of about 0.2 mm. At least one full thread must show below the nut.
6. **Pull the rotor up hard, and push it from side to side.** Any more play is wrong.
7. With a multimeter on the cable, turn the rotor slowly. The switch must **close once in every full turn, and only once**. Shift it a little if not. Then fill the window with silicone.

### The vane

8. Build the vane into its mast in the same way, steps 4 to 6. There is no switch.
9. Put the M8 bolt with its locking nut through the head of the nose. Hold the mast level: the vane should stay where you leave it. If the tail sinks, add the M8 washer.
10. Glue the last magnet into the side of the magnet holder, lying on its edge. When it is firm, glue the holder with epoxy over the lower nut and the end of the bolt. **No glue may reach the bearing.** Let it set for a day with the mast upright, and check that the holder cannot be pulled off. A loose holder gives a wrong direction without any fault showing.
11. Solder about 70 cm of four-wire cable to the compass board, varnish the joints, and tie the board to the compass tray with two thin plastic ties, chip side up. Lead the cable out through the hole in the mast's side.

### The rain unit and the air shield

12. Build the rain unit as in the [rain gauge](https://github.com/boodskap/rain-gauge#assembly), steps 1 to 7: axle, two magnets, reed switch, stop screws, funnel, leaf guard. The switch must be **closed with the bucket down on that side and open on the other**. Give it about 90 cm of cable.
13. Solder about 90 cm of four-wire cable to the air sensor board. Brush clear varnish over the joints, but **not over the small chip**. Lead the cable up through the cap of the shield, and tie the board to the hanging tongue with the chip facing the middle.
14. Bolt a pole socket under the rain plate with four countersunk M4 × 25 mm bolts first, because the rain unit covers them later. Put a wire rope up through the window and out through the groove at the edge, so that both ends hang down. Put four M3 locking nuts into the pockets at the other end. Screw on the rain unit with four M2.5 × 10 mm screws. Hold cap, three rings and bottom together and push the M3 × 50 mm screws up into the nuts. Tighten them gently, crosswise.
15. Lead the air sensor's cable up through the plate and down again beside the socket, tie it to the slots, and seal the hole on top with silicone.

### The case

16. Bolt the other pole socket under the wind plate with four countersunk M4 × 30 mm bolts. Now put the other wire rope through the two small holes under the case's place, so that it lies in the groove on top and both ends hang down.
17. From below, screw the mast to the wind plate with four **M2.5 × 14 mm** screws, and the empty case base with four **M2.5 × 10 mm** screws.
18. For hand wiring, strap the two joined radio boards to the tray with a cable tie through the two slots beside them, and do all the wiring there. Fix the strip board with foam tape, and use no cable tie over the battery. Or prepare the [circuit board](#circuit-board), which goes onto the tray in step 20. Stick the pressure board beside the radio with foam tape. Solder on the panel's plug, the heat switch on wires long enough to reach the battery, and the **6-wire cable with the mast plug**, which goes down through the hole under the case and ends about 20 cm below it.
19. Screw the sunshade to the hood through the spacers with the four M2.5 × 12 mm screws, nuts inside the hood. Bond in the panel, lead its wires through the wire sleeve, and solder on their plug. Seal the panel's edge, the sleeve and the screws with silicone. Stick the LoRa antenna flat inside the hood's long wall.
20. **Leave the case open and the battery out** until the frame stands on the workshop floor and every outside cable is soldered: [see below](#on-the-frame). Then put the soldering iron away. Tape the battery into the case base with the heat switch touching it, unplugged. Screw the tray over them with three **M2.5 × 14 mm** screws. No wire may be pinched. If you use the circuit board, now tape over the screw heads and lay it in as described under [Circuit board](#circuit-board).
21. Check the battery's plus and minus once more with a meter. Plug in the mast, then the panel, then the battery, and close the hood with four M2.5 × 10 mm screws. If the hood does not close easily, shorten the wires with the battery out again. Do not force it.

### On the frame

Build the frame on the ground. Have a plumber cut and thread the pipe.

| Pipe | From the middle of the cross |
|---|---|
| Each arm | 260 mm to the middle of the elbow |
| Each side pipe, up from the elbow | its end 100 mm above the middle of the arm |
| Middle pipe | its end 190 mm above the middle of the arm |
| Pole | [see where to put it](#where-to-put-it) |

- Tighten every threaded joint. Then drill 4.5 mm through **each** joint, fitting and pipe together, and put an M4 bolt with a locking nut through it, so that wind cannot unscrew a pipe. Paint the holes with zinc paint.
- Push the compass tray and the vane mast on the middle pipe. The tray must rest between the pipe's end and the shoulder in the mast. Push the two sockets on the side pipes. Turn both plates so that the solar panel and the air shield point **south** and the rotor and the funnel **north**, and the groove in the vane mast points **north**. Drill the pipes 4.5 mm and fit the M4 × 50 mm bolts.
- Tie all cables along the pipes, below the arm, and never where the rotor or the vane passes. Join them to the 6-wire cable below the wind plate, with glue-lined heat-shrink over every joint, and hang the joints in a loop, so that rain drips off. Solder these joints **before** the battery goes in (step 20). Then seal the hole under the case with silicone.
- Lead each wire rope up and down through the two eyes at the other end of its plate (behind the wind mast, and beside the air shield), then round the arm of the frame **inside the elbow**, so that it cannot slip off. Join it with two clamps. Keep it clear of the rotor.
- **Do not lift or carry the station by the rotor, the vane or the funnel.** Hold it by the pipes.

**Test it on the ground.** Turn the vane round once by hand. Spin the rotor at about one turn a second for ten minutes and tip the bucket ten times. The next reports should show about 4.7 km/h, 2 mm of rain, a direction, and sensible values for the air. `sensor_fault` must be off.

## Where to put it

- **Never above people**, paths, seats or cars, and out of children's reach. Keep the ground around it free as far as the pole is tall.
- **Power lines can kill.** Keep every power line farther away than the whole length of the pole plus 3 m, so that the pole cannot reach one even if it falls or slips while you raise it. If you cannot, choose another place.
- **Keep the free pole short.** This station catches more wind than the wind meter alone.

  | Pole, ordinary steel pipe | At most this much standing free, from the upper wall clamp to the arm |
  |---|---|
  | 1 inch (33.7 mm outside) | **0.8 m** |
  | 1½ inch (48.3 mm outside), with a reducer at the cross | **1.5 m** |

  Fix the pole at two points as far apart as you can, into brick or concrete, or into a firm post. These lengths come from a computer check and a sum for 180 km/h. The brackets, the wall and the ground were **not** checked, so ask someone qualified.
- **The station is heavy**, about 5 kg without the pole by our estimate. Work with a second person, on a calm, dry day, with the hood closed. Work at height is dangerous.
- **Open and high**, away from walls and trees by at least twice their height. Wind wants a high place, and rain a sheltered one, so any single mast is a compromise.
- **Upright.** Check it with a spirit level both ways. A tilted funnel counts wrongly, and a tilted vane swings to one side.
- **Panel toward the midday sun.** In India that means south.
- **Listen for buzzing.** If the frame shakes or buzzes at some wind speed, take it down and shorten or stiffen the pole.
- **Take it down before a cyclone.**

## Calibration

Do this before you trust the numbers.

**Direction**

1. After switching on, turn the vane by hand slowly all the way round. The program then knows the circle and keeps it, also without power. Do it again if you change the frame, because steel nearby moves the circle.
2. Connect USB and open the [Serial Monitor](#settings-over-usb). In the first ten minutes it shows the direction every second.
3. Point the vane's **nose** to north, along the groove in the mast, and then to east. The number must grow by 90. If it shrinks instead, set `VANE_COUNTS_BACKWARDS` in [`config.h`](firmware/weather_station/config.h) to `true` and load the program again.
4. Point the nose to **true north**. A phone's map shows it better than its compass, which the steel disturbs. If it now reads 35, set `offset` to −35.

A wind direction is where the wind comes **from**: 0 is north, 90 east, 180 south, 270 west.

**Wind speed.** Hold a good anemometer at the rotor's height, about half a metre away across the wind, in a steady wind of 15 km/h or more. New `wind_mm_per_turn` = old value × its speed ÷ the station's speed, both over ten minutes. Until then the speed can be wrong by a fifth or more. [More in the wind meter's page](https://github.com/boodskap/wind-meter#calibration).

**Rain.** Let 500 ml of water run into the funnel over 30 minutes or more. That is 44.2 mm of rain. New `rain_um_per_tip` = old value × 44.2 ÷ the millimetres it showed. [More in the rain gauge's page](https://github.com/boodskap/rain-gauge#calibration).

**Pressure.** Set `height_m` to the height of the station above the sea, from a map. Compare with the nearest weather office.

**Air.** Compare with a good thermometer in the shade in the evening. The program has no setting to correct it.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The station has its own card there.
2. Open the card's settings and give it a name. These settings belong to the station:

| Setting | At first | What it does |
|---|---|---|
| **Time between readings** (`period_s`) | 600 s | How often it reports |
| **Wind for one turn** (`wind_mm_per_turn`) | 1300 | Millimetres of wind that pass in one turn, 100 to 20000 |
| **Rain for one tip** (`rain_um_per_tip`) | 200 | Thousandths of a millimetre for each tip, 50 to 2000 |
| **Correction** (`offset`) | 0 | Degrees added to the wind direction |
| **Height above the sea** (`height_m`) | 0 | In metres. With 0 the pressure is sent as measured |

It reports:

| Name | Meaning |
|---|---|
| `wind_speed_kmh` | Average wind of about the last ten minutes |
| `wind_gust_kmh` | Strongest gust of about three seconds since the last report |
| `wind_direction_degrees` | Where the wind comes from. Left out in a calm, and until the vane has been turned round once |
| `rain_24h_mm`, `rain_rate_mmh`, `rain_mm` | Rain of the last 24 hours, how hard it rains, and all rain since the start |
| `temperature_c`, `humidity_percent` | The air in the shield |
| `air_pressure_hpa` | Air pressure |
| `sensor_fault` | Something needs a look: rotor, bucket's circuit, vane, air sensor or pressure sensor. The Serial Monitor tells which |
| `battery_mv`, `charging`, `battery_low` | Its battery |

### Settings over USB

Connect the station by USB and open the Arduino IDE's Serial Monitor at any speed, with line ending "New Line". Type `help` for the commands and `show` for the settings, for example `set height_m 920`. Close the Serial Monitor and the station starts again with them. The 24 hours of rain then begin anew.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. Connect the sensor by USB as [above](#settings-over-usb) and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as the table above.
3. To pass readings on to Boodskap, follow the LoRaWAN steps in your Boodskap Space.

A sensor that has its keys can also be moved from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself.

Settings can be changed with a downlink on port 1. The station takes it after its next reading.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"period_minutes": 15}` | `00 01 88 0E` | Minutes between readings, 1 to 720 |
| `{"wind_mm_per_turn": 1420}` | `00 1D 98 16` | 1420 mm of wind for one turn of the rotor |
| `{"rain_um_per_tip": 206}` | `00 1C 9C 03` | 0.206 mm of rain for one tip |
| `{"offset": -35}` | `00 05 45` | Take 35 degrees off the wind direction |
| `{"height_m": 920}` | `00 1E B0 0E` | The station stands 920 m above the sea |
| `{"link": "receiver"}` | `02` | Go back to the home receiver |

The station keeps within 30 seconds of sending a day, which is The Things Network's fair use limit. On a slow link it therefore reports less often than you asked, and an early report of a gust or a shower may have to wait.

## Battery life

**These are estimates. Nothing has been measured.** With the home receiver the station should use about 4 to 6 mAh a day, so a 500 mAh cell would last **roughly two to three months without any sun**. The panel should refill a day's use in about an hour of good sun. LoRaWAN over a long distance and many gust reports use more. Below 3.55 V it reports only once an hour.

These figures count on a compass board and an air sensor board without a lamp that is always on. If yours has a power LED, remove it, because it can use more than all the rest together.

## Limits and cautions

- **Not for safety decisions**, such as cranes, scaffolding, drones, boats or storm warnings, and not for official records or insurance claims. Reports can get lost, and readings can be far off before calibration.
- **Strength is only a calculation, not a physical test.** We simulated the printed parts that carry wind, solid and in ASA at 60 °C. "Gust" is a brief gust of 180 km/h, and "storm" is three hours at 120 km/h. Both include an allowance for shaking, which takes away half of the strength, or 60% for the rotor. We aimed for at least 2.

  | Part | Gust, times the strength needed | Storm, times the strength needed |
  |---|---|---|
  | Rotor, spinning at its fastest | 2.3 | 2.5 |
  | Wind mast | 2.7 | 2.6 |
  | Wind plate | 2.7 | 2.6 |
  | Pole socket under the wind plate | 3.2 | 3.0 |
  | Vane | 2.8 | 2.7 |
  | Vane mast | 5.4 | 5.1 |
  | Rain plate, worst direction | 2.7 | 2.6 |
  | Pole socket under the rain plate | 3.6 | 3.5 |

  - Own weight for ten years at 60 °C: rain plate 3.6, vane 23.
  - A push of 100 N (about 10 kg) on the solar case: 2.2 outward, 2.5 sideways.
  - Pipe frame of 1 inch steel with 0.8 m of free pole, 180 km/h, **without** an allowance for shaking: 2.0.

  These are for a typical good print. In the same check **a poor print would break in the gust**, which is why we ask for the [pull test](#test-every-print-by-pulling-it). Not checked: screws, bolts, bearings, wire ropes, pipe threads, wall clamps, whether the frame rings in step with the wind, and years of sun and shaking.
- **The vane is not a handle.** It could break if somebody grabs it with 10 kg.
- **Lightning.** A metal pole in an open place can attract it. Do not make it the highest point near a house, ask an electrician about earthing, and stay away from it in a storm. The circuit board's surge chips are only for static and distant storms, and do not change this.
- **Heavy rain reads low**, above about 90 mm an hour even more so, because the station may miss a tip while it sends. Drizzle can dry in the funnel. Snow and hail are not measured properly.
- **The air can read too warm.** The shield has no fan. [A study by TU Wien](https://www.mdpi.com/1424-8220/24/5/1564) found up to 2.8 °C for such a shield in sun without wind.
- **The direction** can be some degrees off, because the steel frame bends the magnet's field. The program corrects a shifted circle, but not a squashed one.
- **The rotor stands beside the vane**, at almost the same height. Wind along the arm reaches one of them after the other, and may read a little low.
- **The total of the rain** is saved every 6 hours and before a restart by USB. If the battery runs flat, up to 6 hours of the count can be lost.
- **Keep fingers, hair and cables away** from the turning rotor.
- **Magnets are dangerous if swallowed.** Keep them away from children.
- **Battery.** Do not use a swollen, dented or unprotected cell. The heat switch acts only on solar charging, not on USB charging.
- **The case** sheds rain but is not sealed against standing water.
- **Privacy.** Readings to the home receiver are signed, so they cannot be forged without your key, but anybody in range can read them. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the weather station and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 410 x 400 x 210 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- The whole mast in a wind tunnel, or on a shaking table, up to storm speed. Look for the speeds at which the frame rings.
- Spin rotors faster and faster behind a shield until they break, new ones and ones that spent a year in the sun, and set the life of the rotor and the vane from that.
- The accuracy of every reading beside a calibrated station for a season.
- The shared pin for both switches, with real cable lengths, in heat, cold and wet.
- The vane's error all the way round, with different pipes and different compass boards.
- Radio range, battery life, rain and dust tightness on real units.

**Improve**

- Mould the rotor and the vane from a glass-filled, sun-proof plastic, and use an aluminium arm without threads.
- Use a magnetic angle chip for the vane, and a chip without contacts for the rotor and the bucket.
- Put the rain gauge on its own post near the ground, which is where weather services want it, and the wind higher up.
- Give the shield a small fan, or correct the reading from sun and wind.
- Notice a vane that has lost its tail, and a blocked funnel.
- The next circuit board: one board with its own certified radio module and proper outdoor plugs, in a case with a gasket and a vent.
- Give every unit its own radio key at the factory.

**Standards and approvals to look at** (named as a starting point, we have not checked the design against them)

- Weather measurement: WMO Guide No. 8. For testing: ISO 17713-1 for rotating anemometers, ISO 17714 for air shields, EN 17277 for rain intensity.
- Wind load on the mast: IS 875 Part 3 in India, and IS 800 for the steel.
- Lightning: IEC 62305 (IS/IEC 62305 in India).
- Radio: equipment type approval (WPC ETA) in India, CE under the Radio Equipment Directive in Europe, FCC in the United States.
- Battery: IEC 62133-2 (IS 16046 in India) and UN 38.3 for transport.
- Case: IEC 60529 for the IP rating.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/weather_station`](firmware/weather_station) | The program. `weather_station.ino`, `shared_pin.h`, `vane_math.h`, `pressure_math.h` and `i2c_sensors.h` are about this station. `wind_math.h` and `rain_math.h` come from the wind meter and the rain gauge. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the circuit board, and the design's source with its strength tests |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has the MIT license too.
