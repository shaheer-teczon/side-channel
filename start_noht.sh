#!/bin/bash

set -e

CPUS=0,1

./disable_prefetchers.sh

echo "Starting VM on CPUs $CPUS ..."
echo "You should be able to connect to your VM in a few seconds. Terminate this session to kill the VM."
echo "If you need your VM's display output, use a VNC client like tigervnc and connect to localhost:5901"

taskset -c $CPUS \
qemu-system-x86_64 -enable-kvm -machine accel=kvm -cpu host -smp 2 -m 2G \
  -drive file=vm.qcow2,if=virtio,format=qcow2,cache=writeback \
  -device virtio-net-pci,netdev=net0 \
  -device qemu-xhci \
  -device usb-tablet \
  -netdev user,id=net0,hostfwd=tcp::2222-:22,hostfwd=tcp::4444-:4444 \
  -vnc 0.0.0.0:1 \
  -name scad-vm
