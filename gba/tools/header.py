"""Complete the fixed AGB boot logo and cartridge header checksum."""
import sys
from pathlib import Path

logo = bytes.fromhex(
    "24ffae51699aa2213d84820a84e409ad11248b98c0817f21a352be199309ce20"
    "10464a4af82731ec58c7e83382e3cebf85f4df94ce4b09c194568ac01372a7fc"
    "9f844d73a3ca9a615897a327fc039876231dc7610304ae56bf38840040a70efd"
    "ff52fe036f9530f197fbc08560d68025a963be03014e38e2f9a234ffbb3e0344"
    "780090cb88113a9465c07c6387f03cafd625e48b380aac7221d4f807")
path = Path(sys.argv[1])
with path.open("r+b") as output:
    output.seek(4)
    output.write(logo)
    title_to_version = output.read(29)
    output.write(bytes([(-0x19 - sum(title_to_version)) & 255]))
