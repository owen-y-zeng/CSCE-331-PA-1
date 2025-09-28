#!/bin/bash

# Sizes in bytes
sizes=(1K 10K 100K 1M 10M 100M)

for sz in "${sizes[@]}"; do
    echo "===================================="
    echo "Creating test.bin of size $sz"
    truncate -s "$sz" BIMDC/test.bin   # makes file of null bytes, size = sz

    echo -n "Transfer time for $sz: "
    /usr/bin/time -f "%e seconds" ./client -f test.bin /dev/null 2>&1
done