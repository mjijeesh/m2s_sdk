# SystemBuilder Component: m3_sys (M2S025-VF256 @ 100 MHz M3 / 200 MHz MDDR DDR2)
set sysbld_name {m3_sys}
set mddr_reg_file [file normalize [file join [pwd] "components/ili9488_maxtouch_ddr/mddr_ddr2_16bit.reg"]]

create_and_configure_core -core_vlnv {Actel:SystemBuilder:SystemBuilder:1.0} -component_name ${sysbld_name} -params {}
open_sb_component -component_name ${sysbld_name}

sb_configure_page -component_name ${sysbld_name} -page_name {DEVICEFEATURES} \
-params {USE_ENVM:0} \
-params {USE_FABRIC_DDR:0} \
-params {USE_MSS_DDR_SDR:0} \
-params {USE_MSS_EXTMEM:1} \
-params {USE_PDMA:0} \
-params {USE_RTC:0} \
-params {USE_SERDESIF0:0} \
-params {USE_SERDESIF0_PCIE:0} \
-params {USE_SERDESIF1:0} \
-params {USE_SERDESIF1_PCIE:0} \
-params {USE_SERDESIF2:0} \
-params {USE_SERDESIF2_PCIE:0} \
-params {USE_SERDESIF3:0} \
-params {USE_SERDESIF3_PCIE:0} \
-params {USE_WATCHDOG:0}

# Configure MDDR Memory Page (16-bit DDR2 + Exported .reg File)
if {[catch {
    sb_configure_page -component_name ${sysbld_name} -page_name {MEMDDR} \
        -params {MSS_EXTMEM_TYPE:DDR2} \
        -params {WIDTH:16_BIT} \
        -params {SECDED:false} \
        -params {AXI_ACCESS:NO_FABRIC_ACCESS} \
        -params {SETTLING_TIME_US:200} \
        -params "IMPORT_REG_FILE:${mddr_reg_file}"
} memddr_err]} {
    puts "WARNING: Primary MEMDDR parameter set note ($memddr_err); trying alternate REG_CONFIG_FILE key..."
    catch {
        sb_configure_page -component_name ${sysbld_name} -page_name {MEMDDR} \
            -params {MEMORY_TYPE:DDR2} \
            -params {DATA_WIDTH:16_BIT} \
            -params "REG_CONFIG_FILE:${mddr_reg_file}"
    }
}

sb_set_fic_direct_mode -component_name ${sysbld_name} -mode {false}

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MM_UART_0}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MM_UART_0} \
-params {MODE:MODE_ASYNC} \
-params {MODE_DUPLEX:MODE_FULL} \
-params {MODEM_MUX:MUX_IO} \
-params {TX_RX_MUX:MUX_FABRIC} \
-params {USE_MODEM:false}

sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MM_UART_1}
sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_CAN}

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_GPIO}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_GPIO} \
-params {ADVANCED_OPTION:true} \
-params {GPIO0_FAB_CAPT:false}  -params {GPIO0_TYPE:CONNECTION_FABRICA} -params {GPIO0_USAGE:USAGE_OUTPUT} \
-params {GPIO1_FAB_CAPT:false}  -params {GPIO1_TYPE:CONNECTION_FABRICA} -params {GPIO1_USAGE:USAGE_OUTPUT} \
-params {GPIO2_FAB_CAPT:false}  -params {GPIO2_TYPE:CONNECTION_FABRICA} -params {GPIO2_USAGE:USAGE_OUTPUT} \
-params {GPIO3_FAB_CAPT:false}  -params {GPIO3_TYPE:CONNECTION_FABRICA} -params {GPIO3_USAGE:USAGE_OUTPUT} \
-params {GPIO4_FAB_CAPT:false}  -params {GPIO4_TYPE:CONNECTION_FABRICA} -params {GPIO4_USAGE:USAGE_OUTPUT} \
-params {GPIO5_FAB_CAPT:false}  -params {GPIO5_TYPE:CONNECTION_FABRICA} -params {GPIO5_USAGE:USAGE_OUTPUT} \
-params {GPIO6_FAB_CAPT:false}  -params {GPIO6_TYPE:CONNECTION_FABRICA} -params {GPIO6_USAGE:USAGE_OUTPUT} \
-params {GPIO7_FAB_CAPT:false}  -params {GPIO7_TYPE:CONNECTION_FABRICA} -params {GPIO7_USAGE:USAGE_INPUT} \
-params {GPIO8_FAB_CAPT:false}  -params {GPIO8_TYPE:CONNECTION_FABRICA} -params {GPIO8_USAGE:USAGE_INPUT} \
-params {GPIO9_FAB_CAPT:false}  -params {GPIO9_TYPE:CONNECTION_FABRICA} -params {GPIO9_USAGE:USAGE_INPUT} \
-params {GPIO10_FAB_CAPT:false} -params {GPIO10_TYPE:CONNECTION_IOA}    -params {GPIO10_USAGE:NOT_USED} \
-params {GPIO11_FAB_CAPT:false} -params {GPIO11_TYPE:CONNECTION_IOA}    -params {GPIO11_USAGE:NOT_USED} \
-params {GPIO12_FAB_CAPT:false} -params {GPIO12_TYPE:CONNECTION_IOA}    -params {GPIO12_USAGE:NOT_USED} \
-params {GPIO13_FAB_CAPT:false} -params {GPIO13_TYPE:CONNECTION_IOA}    -params {GPIO13_USAGE:NOT_USED} \
-params {GPIO14_FAB_CAPT:false} -params {GPIO14_TYPE:CONNECTION_IOA}    -params {GPIO14_USAGE:NOT_USED} \
-params {GPIO15_FAB_CAPT:false} -params {GPIO15_TYPE:CONNECTION_IOA}    -params {GPIO15_USAGE:NOT_USED} \
-params {GPIO16_FAB_CAPT:false} -params {GPIO16_TYPE:CONNECTION_IOA}    -params {GPIO16_USAGE:NOT_USED} \
-params {GPIO17_FAB_CAPT:false} -params {GPIO17_TYPE:CONNECTION_IOA}    -params {GPIO17_USAGE:NOT_USED} \
-params {GPIO18_FAB_CAPT:false} -params {GPIO18_TYPE:CONNECTION_IOA}    -params {GPIO18_USAGE:NOT_USED} \
-params {GPIO19_FAB_CAPT:false} -params {GPIO19_TYPE:CONNECTION_IOA}    -params {GPIO19_USAGE:NOT_USED} \
-params {GPIO20_FAB_CAPT:false} -params {GPIO20_TYPE:CONNECTION_IOA}    -params {GPIO20_USAGE:NOT_USED} \
-params {GPIO21_FAB_CAPT:false} -params {GPIO21_TYPE:CONNECTION_IOA}    -params {GPIO21_USAGE:NOT_USED} \
-params {GPIO22_FAB_CAPT:false} -params {GPIO22_TYPE:CONNECTION_IOA}    -params {GPIO22_USAGE:NOT_USED} \
-params {GPIO23_FAB_CAPT:false} -params {GPIO23_TYPE:CONNECTION_IOA}    -params {GPIO23_USAGE:NOT_USED} \
-params {GPIO24_FAB_CAPT:false} -params {GPIO24_TYPE:CONNECTION_IOA}    -params {GPIO24_USAGE:NOT_USED} \
-params {GPIO25_FAB_CAPT:false} -params {GPIO25_TYPE:CONNECTION_IOA}    -params {GPIO25_USAGE:NOT_USED} \
-params {GPIO26_FAB_CAPT:false} -params {GPIO26_TYPE:CONNECTION_IOA}    -params {GPIO26_USAGE:NOT_USED} \
-params {GPIO27_FAB_CAPT:false} -params {GPIO27_TYPE:CONNECTION_IOA}    -params {GPIO27_USAGE:NOT_USED} \
-params {GPIO28_FAB_CAPT:false} -params {GPIO28_TYPE:CONNECTION_IOA}    -params {GPIO28_USAGE:NOT_USED} \
-params {GPIO29_FAB_CAPT:false} -params {GPIO29_TYPE:CONNECTION_IOA}    -params {GPIO29_USAGE:NOT_USED} \
-params {GPIO30_FAB_CAPT:false} -params {GPIO30_TYPE:CONNECTION_IOA}    -params {GPIO30_USAGE:NOT_USED} \
-params {GPIO31_FAB_CAPT:false} -params {GPIO31_TYPE:CONNECTION_IOA}    -params {GPIO31_USAGE:NOT_USED} \
-params {GPIO_7_0_SET_RESET_SRC:GPIO_SYSREG}   -params {GPIO_7_0_SET_RESET_VAL:RESET_STATE_1} \
-params {GPIO_15_8_SET_RESET_SRC:GPIO_SYSREG}  -params {GPIO_15_8_SET_RESET_VAL:RESET_STATE_1} \
-params {GPIO_23_16_SET_RESET_SRC:GPIO_SYSREG} -params {GPIO_23_16_SET_RESET_VAL:RESET_STATE_1} \
-params {GPIO_31_24_SET_RESET_SRC:GPIO_SYSREG} -params {GPIO_31_24_SET_RESET_VAL:RESET_STATE_1} \
-params {USE_RESET_FABRIC:false}

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_I2C_0}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_I2C_0} \
-params {TX_RX_MUX:MUX_FABRIC} \
-params {USE_FABRIC_BCLK:false} \
-params {USE_FABRIC_SMBUS:false}
sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_I2C_1}
sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_MAC}

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_SPI_0}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_SPI_0} \
-params {NB_SLAVES:1} \
-params {SPI_MUX:MUX_IO}

sb_enable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_SPI_1}
sb_configure_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_SPI_1} \
-params {NB_SLAVES:1} \
-params {SPI_MUX:MUX_FABRIC}
sb_disable_peripheral -component_name ${sysbld_name} -peripheral_name {MSS_USB}

sb_configure_page -component_name ${sysbld_name} -page_name {CLOCK} \
-params {APB0CLK_RATIO:1} \
-params {APB1CLK_RATIO:1} \
-params {FDDR_CLK_DIVISOR:1} \
-params {FDDR_CLK_FREQUENCY:100} \
-params {FIC0CLK_RATIO:1} \
-params {FIC0_AHBL_BYPASS:0} \
-params {FIC1CLK_RATIO:1} \
-params {FIC1_AHBL_BYPASS:0} \
-params {FIC64CLK_RATIO:1} \
-params {GL0_IS_USED:1} \
-params {GL0_OUT_0_FREQ:100.00} \
-params {GL1_IS_USED:0} \
-params {GL1_OUT_0_FREQ:} \
-params {GL2_IS_USED:0} \
-params {GL2_OUT_0_FREQ:} \
-params {GL3_IS_USED:0} \
-params {GL3_OUT_0_FREQ:} \
-params {M3CLK_FREQUENCY:100} \
-params {MDDRCLK_RATIO:2} \
-params {PLL_LOCK_USED:1} \
-params {RCOSC_1MHZ_DRIVES_CCC:0} \
-params {RCOSC_1MHZ_DRIVES_FAB:0} \
-params {RCOSC_1MHZ_IS_USED:0} \
-params {RCOSC_25_50MHZ_DRIVES_CCC:0} \
-params {RCOSC_25_50MHZ_DRIVES_FAB:0} \
-params {RCOSC_25_50MHZ_IS_USED:0} \
-params {SYSCLK_FREQUENCY:50} \
-params {SYSCLK_SOURCE:IO_HARDWIRED} \
-params {XTLOSC_DRIVES_CCC:0} \
-params {XTLOSC_DRIVES_FAB:0} \
-params {XTLOSC_FREQ:0.0} \
-params {XTLOSC_IS_USED:0} \
-params {XTLOSC_SRC:CRYSTAL}

sb_configure_page -component_name ${sysbld_name} -page_name {CM3} \
-params {MPU_USED:true} \
-params {RX_EV_USED:false} \
-params {SLEEPDEEP_USED:false} \
-params {SLEEPHOLD_USED:false} \
-params {SLEEPING_USED:false} \
-params {STCALIB:0x2000000} \
-params {STCLK_DIVISOR:STCLK_DIVISOR_32} \
-params {TRACECLK_DIV2_SEL:false} \
-params {TRACE_USED:false} \
-params {TX_EV_USED:false}

sb_configure_page -component_name ${sysbld_name} -page_name {CACHECONTROLLER} \
-params {CACHE_ENABLED:true} \
-params {CC_CACHE_REGION:128MB_0001}

sb_configure_page -component_name ${sysbld_name} -page_name {SWITCH} \
-params {CORTEXM3_REMAP:ENVM} \
-params {ENVM_REMAP_BASE_ADDRESS:0x00000000} \
-params {ENVM_REMAP_FABRIC_BASE_ADDRESS:0x00000000} \
-params {ENVM_REMAP_FABRIC_IS_USED:false} \
-params {ENVM_REMAP_REGION_SIZE:256} \
-params {ESRAM_MAX_LAT_SW_MAX_LATENCY_ESRAM0:8} \
-params {ESRAM_MAX_LAT_SW_MAX_LATENCY_ESRAM1:8} \
-params {SW_WEIGHT_FAB_0:1} \
-params {SW_WEIGHT_FAB_1:1} \
-params {SW_WEIGHT_G:1} \
-params {SW_WEIGHT_GIGE:1} \
-params {SW_WEIGHT_HPDMA:1} \
-params {SW_WEIGHT_IC:1} \
-params {SW_WEIGHT_PDMA:1} \
-params {SW_WEIGHT_S:1} \
-params {SW_WEIGHT_USB:1}

sb_configure_page -component_name ${sysbld_name} -page_name {EDAC} \
-params {EDAC_ENABLE_CAN_EDAC_EN:false} \
-params {EDAC_ENABLE_CC_EDAC_EN:false} \
-params {EDAC_ENABLE_ESRAM0_EDAC_EN:false} \
-params {EDAC_ENABLE_ESRAM1_EDAC_EN:false} \
-params {EDAC_ENABLE_MAC_EDACRX_EN:false} \
-params {EDAC_ENABLE_MAC_EDACTX_EN:false} \
-params {EDAC_ENABLE_USB_EDAC_EN:false} \
-params {EDAC_INT_ENABLE_CAN:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_CC:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_ESRAM0:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_ESRAM1:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_MAC_EDACRX:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_MAC_EDACTX:DISABLE_ALL} \
-params {EDAC_INT_ENABLE_MDDR_ECC_INT_EN:false} \
-params {EDAC_INT_ENABLE_USB:DISABLE_ALL} \
-params {EXPOSE_EDAC_ERROR:false}

generate_sb_component -component_name ${sysbld_name}
close_sb_component -component_name ${sysbld_name}
