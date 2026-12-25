"""Weather station board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
from boardkit import Board, run
b = Board("weather_station", "Weather station board", version="0.2",
          outline=[(-34, -20, 4.5), (34, -20, 4.5), (34, 20, 4.5), (-17.9, 20), (-17.9, 10.3), (-34, 10.3)],
          notes=["Pins as in weather_station.ino: D0 rotor and rain switch together, D6 SCL, D7 SDA.",
                 "D0 levels: rain switch open 100 %, closed 82 %. With the rotor's switch closed 91 % and 76 %."])
# The radio boards' pins keep clear of the steel tray screw heads at (31, 15.5) and (31, -15.5): do not move them outward
b.core(xiao=(20.3, 9.6), wio=(20.3, -9.0), rot=-90, d0="SWITCHES", d6="SCL", d7="SDA")
b.battery(plug=(-15.3, 14.0), fet=(13.9, 10.4), res=(14.1, 6.4))
b.solar(panel=(-7.8, 13.9), switch=(0.6, 13.9), zener=(16.7, -6.4), schottky=(20.3, -6.4), zener_rot=90, schottky_rot=90)
b.radio_caps(c10u=(28.5, -5.0), c100n=(24.6, -9.2), rot10=90)
B = "Cable to the mast"
b.jst("J4", "XH", 6, "MAST", {1: "OUT_3V3", 2: "GND", 3: "OUT_SCL", 4: "OUT_SDA", 5: "RAIN", 6: "ROTOR"}, (-29.4, -13.8), 90,
      {1: "3V", 2: "G", 3: "CL", 4: "DA", 5: "RN", 6: "RO"}, B)
# A short circuit in the cable must not take the radio's supply down
# Right at the plug, before any resistor: takes static and the spikes that lightning nearby puts on the cable
b.add("U3", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", {1: "OUT_SCL", 2: "GND", 3: "OUT_SDA", 4: "OUT_SDA", 5: "OUT_3V3", 6: "OUT_SCL"}, (-21.4, -10.6), 0, "USBLC6-2SC6", "Protection against static and surges for two wires, SOT-23-6", B)
b.add("U4", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", {1: "RAIN", 2: "GND", 3: "ROTOR", 4: "ROTOR", 5: "OUT_3V3", 6: "RAIN"}, (-21.4, -3.4), 0, "USBLC6-2SC6", "Protection against static and surges for two wires, SOT-23-6", B)
b.res("R2", "47", {1: "+3V3", 2: "OUT_3V3"}, (-14.6, -16.6), 0, "1206", B)
b.cap("C3", "1uF", {1: "OUT_3V3", 2: "GND"}, (-14.6, -13.6), 0, block=B)
b.res("R3", "100", {1: "SCL", 2: "OUT_SCL"}, (-14.6, -10.6), 0, block=B)
b.res("R4", "100", {1: "SDA", 2: "OUT_SDA"}, (-14.6, -7.6), 0, block=B)
B = "Rain switch and rotor switch on one pin"
b.res("R5", "100k", {1: "+3V3", 2: "SWITCHES"}, (4.4, -16.6), 0, block=B)
b.cap("C4", "470pF", {1: "SWITCHES", 2: "GND"}, (4.4, -13.4), 0, kind="C0G 50 V", block=B)
b.res("R6", "470k", {1: "SWITCHES", 2: "RAIN"}, (-14.6, -4.6), 0, block=B)
b.res("R7", "1k", {1: "SWITCHES", 2: "ROTOR_IN"}, (-5.6, -16.6), 0, block=B)
b.cap("C5", "4.7nF", {1: "ROTOR_IN", 2: "ROTOR"}, (-5.6, -13.4), 0, kind="C0G 50 V", block=B)
b.res("R8", "1M", {1: "ROTOR_IN", 2: "ROTOR"}, (-5.6, -10.2), 0, block=B)
b.wires("J5", 4, "PRESSURE", {1: "+3V3", 2: "GND", 3: "SCL", 4: "SDA"}, (-5.6, 6.6), 0, {1: "VCC", 2: "GND", 3: "SCL", 4: "SDA"}, "Air pressure board (GY-BMP280)")
run(b)
