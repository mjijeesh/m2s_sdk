set remotetimeout 15
set breakpoint auto-hw on
set remote hardware-breakpoint-limit 6
set remote hardware-watchpoint-limit 4

target extended-remote :3333
monitor reset halt
load
monitor reset halt
thbreak main
continue
