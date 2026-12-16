Import("env")
import os
import shutil

# Remove AVR-only arduino-libraries/SD pulled in transitively by Adafruit_ST7735
# so PlatformIO uses the built-in ESP32 SD library instead.
libdeps_sd = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"), "SD")
if os.path.isfile(os.path.join(libdeps_sd, "src", "utility", "Sd2PinMap.h")):
    shutil.rmtree(libdeps_sd, ignore_errors=True)
