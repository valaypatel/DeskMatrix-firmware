---
description: Compile the firmware locally with the same flags as the Build Firmware CI
---

Compile the firmware with the same FQBN and build properties as
`.github/workflows/build.yml` (re-read that file first; if its flags differ
from the command below, use the workflow's).

1. Check `arduino-cli` is installed and `esp32:esp32@3.0.0` plus the libraries
   from [SETUP.md](../../SETUP.md) are present (`arduino-cli core list`,
   `arduino-cli lib list`). If not, report what is missing and stop; do not
   install anything unasked.
2. Check `firmware/DeskMatrix/secrets.h` exists. If it does not, stop and tell
   the user to copy `secrets.h.example` themselves (SETUP.md). Never create
   it or put credentials in it.
3. Run:

```bash
arduino-cli compile \
  --fqbn esp32:esp32:esp32s3:FlashSize=32M,PSRAM=opi,PartitionScheme=app5M_little24M_32MB,CDCOnBoot=cdc \
  --build-property "build.partitions=large_littlefs_32MB" \
  --build-property "upload.maximum_size=4718592" \
  --output-dir build \
  firmware/DeskMatrix/DeskMatrix.ino
```

4. Report success with the binary size (`build/DeskMatrix.ino.bin`), or the
   first real compiler error with `file:line`. If it failed and the cause is
   unclear, offer the `build-debugger` subagent. A successful compile does not
   verify behaviour on the device. Do not commit `build/`.
