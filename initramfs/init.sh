echo "-- ALOR/vantage bring-up --"
cat /proc/version
cat /proc/cmdline
cat /proc/partitions
ls /sys/fs/pstore 2>/dev/null && cat /sys/fs/pstore/console-ramoops-0 2>/dev/null
