Import("env")
import os
import subprocess

def generate_webbin(source, target, env):
    """Generate all-in-one.bin for web flashing"""
    print(">> Generating all-in-one.bin for web flashing...")

    build_dir = env.subst("$BUILD_DIR")
    project_dir = env.subst("$PROJECT_DIR")

    # File paths
    bootloader_bin = os.path.join(build_dir, "bootloader.bin")
    partitions_bin = os.path.join(build_dir, "partitions.bin")
    firmware_bin = os.path.join(build_dir, "firmware.bin")
    littlefs_bin = os.path.join(build_dir, "littlefs.bin")
    output_bin = os.path.join(project_dir, "all-in-one.bin")

    # Check if all required files exist
    required_files = [
        (bootloader_bin, "0x0000"),
        (partitions_bin, "0x8000"),
        (firmware_bin, "0x10000"),
        (littlefs_bin, "0x3b0000")  # Typical LittleFS partition address for ESP32-S3
    ]

    missing_files = []
    for file_path, _ in required_files:
        if not os.path.exists(file_path):
            missing_files.append(file_path)

    if missing_files:
        print(f">> Warning: Missing files for all-in-one.bin generation: {missing_files}")
        return

    # Use esptool to merge binaries
    try:
        cmd = [
            "python", "-m", "esptool",
            "--chip", "esp32s3",
            "merge_bin",
            "-o", output_bin,
            "--flash_mode", "dio",
            "--flash_freq", "80m",
            "--flash_size", "8MB"
        ]

        # Add file addresses
        for file_path, address in required_files:
            cmd.extend([address, file_path])

        subprocess.run(cmd, check=True, cwd=project_dir)
        print(f">> Successfully generated: {output_bin}")

    except subprocess.CalledProcessError as e:
        print(f">> Error generating all-in-one.bin: {e}")
    except FileNotFoundError:
        print(">> Error: esptool not found. Install with: pip install esptool")

# Add the post-action to generate webbin after firmware is built
env.AddPostAction("$BUILD_DIR/firmware.bin", generate_webbin)