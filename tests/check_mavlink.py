#!/usr/bin/env python3
"""Reads the EFI_STATUS frame of the library with pymavlink. Skipped if that is not installed."""
import subprocess, sys
try:
    from pymavlink.dialects.v20 import ardupilotmega as mav
except ImportError:
    print("pymavlink is not installed, MAVLink not checked")
    sys.exit(0)
text, rpm, egt, fuel = subprocess.check_output([sys.argv[1], "mavlink"], text=True).split()
link = mav.MAVLink(None)
msg = link.parse_char(bytes.fromhex(text))
assert msg and msg.get_type() == "EFI_STATUS", msg
assert msg.get_srcSystem() == 42 and msg.get_srcComponent() == 7 and msg.health == 1
assert msg.rpm == float(rpm) + 0.5 and msg.exhaust_gas_temperature == float(egt) + 0.5
assert abs(msg.fuel_pressure - (float(fuel) + 0.5) * 100) < 0.1
print("MAVLink EFI_STATUS: read by pymavlink, 0 failures")
