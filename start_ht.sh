#!/bin/bash

set -e

CORES=$(cat /sys/devices/system/cpu/cpu0/topology/thread_siblings_list)
CPUS=$(printf '%s\n' "$CORES" | sed 's/[- ]/,/g')

./disable_prefetchers.sh

if [[ $CPUS == *,* ]]; then
  echo "Starting VM on thread sibling CPUs $CPUS ..."
  echo "You should be able to connect to your VM in a few seconds. Terminate this session to kill the VM."
  echo "If you need your VM's display output, use a VNC client like tigervnc and connect to localhost:5901"
else
  echo "Your CPU does not seem to support simultaneous multithreading, please use start_noht.sh instead."
  exit 1
fi

taskset -c $CPUS \
qemu-system-x86_64 -enable-kvm -machine accel=kvm -cpu host -smp 2 -m 2G \
  -drive file=vm.qcow2,if=virtio,format=qcow2,cache=writeback \
  -device virtio-net-pci,netdev=net0 \
  -device qemu-xhci \
  -device usb-tablet \
  -netdev user,id=net0,hostfwd=tcp::2222-:22,hostfwd=tcp::4444-:4444 \
  -vnc 0.0.0.0:1 \
  -name scad-vm
