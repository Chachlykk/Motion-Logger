#!/bin/sh

U=motion_logger
d=/sys$1

[ -d "$d" ] || exit 0

find "$d/" -maxdepth 2 -type f -perm -200 ! -path "*/power/*" \
    -exec chown $U:$U {} + 2>/dev/null

exit 0
