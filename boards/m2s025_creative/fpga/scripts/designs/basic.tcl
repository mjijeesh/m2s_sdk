# ==============================================================================
# Design Manifest: basic (Base MSS + LEDs + SW2/3 + UART0 + SST26 SPI0 Flash)
# ==============================================================================
set prj_name       "m2s_basic"
set top_module     "basic_soc"
set top_root       "basic_soc::work"
set overwrite_prj  0

set design_sources {
    "components/basic/m3_sys.tcl"
    "components/basic/basic_soc.tcl"
}

set io_pdc_dir   [file join $repo_root "constraints" "common" "io"]
set io_pdc_files {
    "clk.pdc"
    "leds.pdc"
    "buttons.pdc"
    "uart.pdc"
    "sst26_flash.pdc"
}
set extra_sdc    [file join $repo_root "constraints" "common" "board_timing.sdc"]
