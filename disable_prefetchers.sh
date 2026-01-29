#!/bin/bash

# This script temporarily disables your CPU's hardware prefetchers.
# This will significantly reduce the noise you experience with Meltdown.
# To re-enable them, reboot your machine. This script must run in the host, not the guest.

if [ ! -f "/usr/bin/wrmsr" ]; then
  if [ ! -f "/usr/sbin/wrmsr" ]; then
    echo "Warning: /usr/sbin/wrmsr does not exist! Please install the msr-tools package before launching the VM!"
  fi
fi

if [ "$(id -u)" -ne 0 ]; then
    echo "Error: Please run this script with root privileges"
    echo "To reduce the noise you experience while designing your exploit, the launch scripts temporarily disable your CPU's hardware prefetchers until you reboot. This requires root privileges, and we HIGHLY recommend you do it (for your own sanity and mental wellbeing). If you want to know what is going on, have a look at 'disable_prefetchers.sh'."
    exit 1
fi

sudo modprobe msr

if grep -q '^vendor_id.*GenuineIntel' /proc/cpuinfo; then
    echo "Running on an Intel CPU"
    sudo wrmsr -a 0x1a4 0x7 > /dev/null 2>&1 || true
    sudo wrmsr -a 0x1a4 0xf > /dev/null 2>&1 || true
    sudo wrmsr -a 0x1a4 0x1f > /dev/null 2>&1 || true
    sudo wrmsr -a 0x1a4 0x2f > /dev/null 2>&1 || true
    sudo wrmsr -a 0x1a4 0xff > /dev/null 2>&1 || true
    sudo wrmsr -a 0x1a4 0x13f > /dev/null 2>&1 || true
elif grep -q '^vendor_id.*AuthenticAMD' /proc/cpuinfo; then
    echo "Running on an AMD CPU"
    sudo wrmsr -a 0xc0011022 $(printf "0x%X" $(( $(sudo rdmsr -u 0xc0011022) | 0xa000 ))) > /dev/null 2>&1 || true
    sudo wrmsr -a 0xc001102b $(printf "0x%X" $(( $(sudo rdmsr -u 0xc001102b) | 0x70008 ))) > /dev/null 2>&1 || true
    sudo wrmsr -a 0xc0000108 0x2f > /dev/null 2>&1 || true
else
    echo "Unknown or unsupported CPU. Please don't run this on Apple Silicon or a Raspberry Pi."
    exit 1
fi
