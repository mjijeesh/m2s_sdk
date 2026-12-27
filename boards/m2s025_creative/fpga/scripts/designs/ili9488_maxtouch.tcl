# ==============================================================================
# Design Manifest: ili9488_maxtouch (MikroBUS ILI9488 SPI1 + maXTouch I2C0)
# ==============================================================================
set prj_name       "m2s_ili9488_maxtouch"
set top_module     "ili9488_maxtouch_soc"
set top_root       "ili9488_maxtouch_soc::work"
set overwrite_prj  0

set design_sources {
    "components/ili9488_maxtouch/m3_sys.tcl"
    "components/ili9488_maxtouch/ili9488_maxtouch_soc.tcl"
}

set io_pdc_dir   [file join $repo_root "constraints" "common" "io"]
set io_pdc_files {
    "clk.pdc"
    "leds.pdc"
    "buttons.pdc"
    "uart.pdc"
    "sst26_flash.pdc"
    "ili9488_maxtouch.pdc"
}
set extra_sdc    [file join $repo_root "constraints" "common" "board_timing.sdc"]
