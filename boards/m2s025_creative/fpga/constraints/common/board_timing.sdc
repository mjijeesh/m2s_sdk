# Base 50 MHz oscillator input on M2S025 Creative Board (Pin H16)
create_clock -name {CLK_50M} -period 20.000 [ get_ports { CLK_50M } ]
