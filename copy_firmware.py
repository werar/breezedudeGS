Import("env")
import shutil
import os

def copy_firmware(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    firmware_bin = os.path.join(build_dir, "firmware.bin")
    littlefs_bin = os.path.join(build_dir, "littlefs.bin")

    # Copy firmware binary
    if os.path.exists(firmware_bin):
        shutil.copyfile(firmware_bin, "firmware_update.bin")
        print(f"Copied {firmware_bin} to firmware_update.bin")

    # Copy LittleFS binary if it exists
    if os.path.exists(littlefs_bin):
        shutil.copyfile(littlefs_bin, "littlefs.bin")
        print(f"Copied {littlefs_bin} to littlefs.bin")
    else:
        print("Warning: littlefs.bin not found. Run 'pio run -t buildfs' to generate it.")

def before_build_fs(*args, **kwargs):
    env.Execute("python -m platformio run --target buildfs")

env.AddPostAction("$BUILD_DIR/firmware.bin", copy_firmware)
env.AddPostAction("buildprog", before_build_fs)