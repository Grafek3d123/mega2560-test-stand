"""Board profiles for the test stand."""

PROFILES = {
    "atmega2560": {
        "name": "ATmega2560 (Arduino Mega 2560 R3)",
        "mcu": "atmega2560",
        "flash_size": 262144,
        "baud": 115200,
        "vid": 0x2341,
        "pid": 0x0042,
    },
}

DEFAULT_PROFILE = "atmega2560"


def get_profile(name=None):
    name = name or DEFAULT_PROFILE
    if name not in PROFILES:
        raise ValueError("Unknown profile: {}".format(name))
    return PROFILES[name]