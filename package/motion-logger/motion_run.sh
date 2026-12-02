#!/bin/sh
sleep 1
exec chpst -u motion_logger /usr/bin/motion_logger 2>&1 | logger -t motion-logger
