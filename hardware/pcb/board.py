"""Air monitor board, in the monitor's own case. x and y are the case's own (as in case.part.txt)."""
import boardkit
from boardkit import Board, run

# KiCad wants a "power source" on the regulator's input. Here it comes through a diode and a fuse, which
# KiCad does not count as one, so the pin is described as an ordinary one.
_symbol = boardkit.symbol
def symbol(lib_id):
    s = _symbol(lib_id)
    if lib_id.endswith(":MCP1826S"):
        for unit in boardkit.kids(s, "symbol"):
            for p in boardkit.kids(unit, "pin"):
                if p[1] == "power_in" and boardkit.bare(boardkit.kids(p, "name")[0][1]) == "VI": p[1] = "passive"
    return s
boardkit.symbol = symbol

b = Board("air_monitor", "Air monitor board",
          outline=[(-32.0, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (32.4, 41.7), (32.4, 48.0, .3), (38.4, 48.0),
                   (38.4, 69.7), (18.8, 69.7), (18.8, 68.4, .3), (2.8, 68.4, .3), (2.8, 70.7), (-32.0, 70.7)],
          radius=0.6, date="2026-12-26", holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (-20.2, 59.6, 2.2)],
          texts=[("3V3", -23.8, 60.2, {"size": 0.8}), ("G", -24.2, 62.7, {"size": 0.8}), ("SDA", -23.8, 65.2, {"size": 0.8}), ("SCL", -23.8, 67.7, {"size": 0.8})],
          notes=["Pins as in air_monitor.ino: D6 is SCL, D7 is SDA of the air sensor. D0 is free.",
                 "Whichever is higher, USB or the battery, feeds the 3.3 V regulator of the air sensor through D1 or D2.",
                 "The regulator is a low-drop type (MCP1826S, 1 A). Don't use an AMS1117: it needs more than 1 V to spare."])
# The USB socket points at the charger's cable
b.core(xiao=(28.4, 58.8), wio=(-7.6, 59.7), rot=0, d0=None, d6="SCL", d7="SDA")
b.battery(plug=(-28.6, 48.4), fet=(-14.6, 44.6), res=(-10.4, 44.6), res_rot=270)
b.radio_caps(c10u=(-7.6, 65.8), c100n=(-7.6, 63.4))

B = "Mains charger or battery, whichever is higher"
b.add("D1", "Diode:1N5819", "Diode_SMD:D_SMA", "SS14", {1: "SYS_PWR", 2: "+5V"}, (9.6, 44.6), 0, "SS14", "Schottky diode 40 V 1 A, SMA", B)
b.add("D2", "Diode:1N5819", "Diode_SMD:D_SMA", "SS14", {1: "SYS_PWR", 2: "BAT+"}, (-3.2, 44.6), 180, "SS14", "Schottky diode 40 V 1 A, SMA", B)
b.add("F1", "Device:Polyfuse", "Fuse:Fuse_1812_4532Metric", "750mA hold", {1: "SYS_PWR", 2: "REG_PWR"}, (-7.6, 50.6), 0, "Resettable fuse, 750 mA hold, 6 V or more, 1812", "Resettable fuse, 1812", B)
b.res("R2", "1k", {1: "+5V", 2: "GND"}, (18.0, 44.6), 0, block=B)      # drains an idle charger, so that a power cut is noticed

B = "3.3 V for the air sensor"
b.cap("C3", "10uF", {1: "REG_PWR", 2: "GND"}, (4.0, 51.0), 90, "0805", "X5R 16 V", B)
b.add("U3", "Regulator_Linear:MCP1826S", "Package_TO_SOT_SMD:SOT-223-3_TabPin2", "MCP1826S-3302E/DB", {1: "REG_PWR", 2: "GND", 3: "AIR_PWR"}, (10.6, 52.6), 0, "MCP1826S-3302E/DB", "Low-drop regulator 3.3 V 1 A, SOT-223", B)
b.cap("C4", "10uF", {1: "AIR_PWR", 2: "GND"}, (4.0, 55.6), 90, "0805", "X5R 10 V", B)
b.add("C5", "Device:C_Polarized", "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm", "100uF 10V", {1: "AIR_PWR", 2: "GND"}, (9.4, 63.4), 0, "100 uF 10 V, 6.3 mm wide, at most 12 mm high", "Electrolytic capacitor 100 uF 10 V, 6.3 mm", B)

B = "Air sensor (SEN66)"
b.jst("J2", "XH", 4, "AIR SENSOR", {1: "AIR_PWR", 2: "GND", 3: "SDA", 4: "SCL"}, (-28.6, 60.2), 90, None, B)
b.res("R3", "10k", {1: "AIR_PWR", 2: "SDA"}, (16.0, 60.0), 90, block=B)
b.res("R4", "10k", {1: "AIR_PWR", 2: "SCL"}, (16.0, 64.6), 90, block=B)
run(b)
