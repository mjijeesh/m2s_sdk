# ==============================================================================
# Design Manifest: hx8347d_xpt2046 (Arduino Header HX8347D SPI1 + XPT2046 SPI1)
# ==============================================================================
set prj_name       "m2s_hx8347d_xpt2046"
set top_module     "hx8347d_xpt2046_soc"
set top_root       "hx8347d_xpt2046_soc::work"
set overwrite_prj  0

set design_sources {
    "components/hx8347d_xpt2046/m3_sys.tcl"
    "components/hx8347d_xpt2046/hx8347d_xpt2046_soc.tcl"
}

set io_pdc_dir   [file join $repo_root "constraints" "common" "io"]
set io_pdc_files {
    "clk.pdc"
    "leds.pdc"
    "buttons.pdc"
    "uart.pdc"
    "sst26_flash.pdc"
    "hx8347d_xpt2046.pdc"
}
set extra_sdc    [file join $repo_root "constraints" "common" "board_timing.sdc"]
