# ==============================================================================
# Libero SoC 2025.2 Modular Project Creation, Firmware Export & Flow Script
# Target  : SmartFusion2 PA4M2500_N (M2S025) - vf256 - STD - COM
# Designs : basic | ili9488_maxtouch | ili9488_maxtouch_ddr | hx8347d_xpt2046
# ==============================================================================

set script_dir  [file normalize [file dirname [info script]]]
set repo_root   [file normalize [file join $script_dir ".."]]
set designs_dir [file join $script_dir "designs"]

set build_dir  [file join $repo_root "build"]
set design_arg "ili9488_maxtouch"
set run_mode   "CREATE"

set valid_modes {
    CREATE
    EXPORT_FIRMWARE
    EXPORT_FW
    SYNTHESIZE
    PLACE_AND_ROUTE
    PNR
    VERIFY_TIMING
    TIMING
    BITFILE
    PROGRAM
    ALL
}

set raw_tokens {}
if {[info exists argv] && [llength $argv] > 0} {
    foreach tok $argv {
        set trimmed [string trim $tok]
        if {$trimmed ne ""} {
            lappend raw_tokens $trimmed
        }
    }
}

set force_clean 0
set arg_tokens {}
foreach tok $raw_tokens {
    set up [string toupper $tok]
    if {$up in {CLEAN RECREATE FORCE}} {
        set force_clean 1
    } else {
        lappend arg_tokens $tok
    }
}

set argc_norm [llength $arg_tokens]
if {$argc_norm == 1} {
    set a0_upper [string toupper [lindex $arg_tokens 0]]
    if {$a0_upper in $valid_modes} {
        set run_mode $a0_upper
    } else {
        set design_arg [lindex $arg_tokens 0]
    }
} elseif {$argc_norm == 2} {
    set design_arg [lindex $arg_tokens 0]
    set run_mode   [string toupper [lindex $arg_tokens 1]]
} elseif {$argc_norm >= 3} {
    set design_arg [lindex $arg_tokens 0]
    set run_mode   [string toupper [lindex $arg_tokens 1]]
    set build_dir  [file normalize [lindex $arg_tokens 2]]
}

if {$run_mode eq "PNR"}       { set run_mode "PLACE_AND_ROUTE" }
if {$run_mode eq "TIMING"}    { set run_mode "VERIFY_TIMING" }
if {$run_mode eq "EXPORT_FW"} { set run_mode "EXPORT_FIRMWARE" }

if {$run_mode ni $valid_modes} {
    puts "ERROR: Invalid mode '$run_mode'. Valid modes: $valid_modes"
    return -code error
}

# Support legacy design aliases transparently
if {$design_arg eq "maxtouch_ac320007"} {
    puts "INFO: Mapping legacy design alias 'maxtouch_ac320007' -> 'ili9488_maxtouch'"
    set design_arg "ili9488_maxtouch"
} elseif {$design_arg eq "waveshare_lcd"} {
    puts "INFO: Mapping legacy design alias 'waveshare_lcd' -> 'hx8347d_xpt2046'"
    set design_arg "hx8347d_xpt2046"
}

if {[file exists $design_arg]} {
    set manifest [file normalize $design_arg]
} elseif {[file exists [file join $designs_dir $design_arg]]} {
    set manifest [file normalize [file join $designs_dir $design_arg]]
} else {
    set manifest [file normalize [file join $designs_dir "${design_arg}.tcl"]]
}

if {![file exists $manifest]} {
    set avail [lsort [glob -nocomplain -directory $designs_dir -tails *.tcl]]
    puts "ERROR: Design manifest not found: $manifest"
    puts "Available manifests in $designs_dir: $avail"
    return -code error
}

puts "INFO: Loading manifest '$manifest' | design='$design_arg' | mode='$run_mode' | clean=$force_clean | build_dir='$build_dir'"

set prj_name           "m2s_basic"
set top_module         "basic_soc"
set top_root           "basic_soc::work"
set design_sources     {}
set io_pdc_dir         [file join $repo_root "constraints" "common" "io"]
set io_pdc_files       {}
set extra_sdc          ""
set overwrite_prj      0

source $manifest

set prj_dir    [file join $build_dir $prj_name]
set prjx_file  [file join $prj_dir "${prj_name}.prjx"]
set fw_exp_dir [file join $prj_dir "export" "firmware"]

proc set_tool_constraints {tool module_root module_short file_list} {
    if {[llength $file_list] == 0} {
        return
    }
    puts "INFO: Associating with $tool ($module_root): $file_list"
    set cmd [list organize_tool_files -tool $tool]
    foreach f $file_list {
        lappend cmd -file $f
    }
    lappend cmd -module $module_root -input_type {constraint}
    if {[catch { eval $cmd } err]} {
        set cmd2 [list organize_tool_files -tool $tool]
        foreach f $file_list {
            lappend cmd2 -file $f
        }
        lappend cmd2 -module $module_short -input_type {constraint}
        if {[catch { eval $cmd2 } err2]} {
            puts "WARNING: $tool constraint association note: $err2"
        }
    }
}

proc run_stage {tool_name {params ""}} {
    puts "INFO: Running stage $tool_name"
    if {$params ne ""} {
        if {[catch { configure_tool -name $tool_name -params $params } cfg_err]} {
            puts "WARNING: configure_tool($tool_name) note: $cfg_err"
        }
    }
    run_tool -name $tool_name
}

proc do_export_firmware {} {
    global fw_exp_dir prj_dir
    puts "INFO: Exporting firmware configuration (drivers_config) to: $fw_exp_dir"
    file delete -force $fw_exp_dir
    file mkdir $fw_exp_dir

    # Export raw firmware / drivers_config without generating an IDE workspace (-create_project 0)
    if {[catch {
        export_firmware \
            -export_dir $fw_exp_dir \
            -create_project 0 \
            -software_ide {SoftConsole}
    } err1]} {
        puts "INFO: Retrying export_firmware with minimal -export_dir syntax ($err1)..."
        if {[catch {
            export_firmware -export_dir $fw_exp_dir
        } err2]} {
            # Fallback check: Libero also generates <prj_dir>/firmware/drivers_config during SmartDesign generation
            set internal_cfg [file join $prj_dir "firmware" "drivers_config" "sys_config" "sys_config.c"]
            if {[file exists $internal_cfg]} {
                puts "WARNING: export_firmware Tcl command note ($err2); using generated [file join $prj_dir firmware drivers_config]"
                file copy -force [file join $prj_dir "firmware" "drivers_config"] $fw_exp_dir
            } else {
                error "export_firmware failed: $err2"
            }
        }
    }
    puts "INFO: Firmware configuration exported successfully -> [file join $fw_exp_dir drivers_config]"
}

proc create_and_wire_project {} {
    global prj_dir prj_name repo_root design_sources
    global top_root top_module io_pdc_dir io_pdc_files extra_sdc

    new_project \
        -location $prj_dir \
        -name $prj_name \
        -project_description {} \
        -block_mode 0 \
        -standalone_peripheral_initialization 0 \
        -instantiate_in_smartdesign 1 \
        -ondemand_build_dh 1 \
        -use_relative_path 0 \
        -linked_files_root_dir_env {} \
        -hdl {VERILOG} \
        -family {SmartFusion2} \
        -die {PA4M2500_N} \
        -package {vf256} \
        -speed {STD} \
        -die_voltage {1.2} \
        -part_range {COM} \
        -adv_options {DSW_VCCA_VOLTAGE_RAMP_RATE:100_MS} \
        -adv_options {IO_DEFT_STD:LVTTL} \
        -adv_options {PLL_SUPPLY:PLL_SUPPLY_33} \
        -adv_options {RESERVEMIGRATIONPINS:1} \
        -adv_options {RESTRICTPROBEPINS:0} \
        -adv_options {RESTRICTSPIPINS:0} \
        -adv_options {SYSTEM_CONTROLLER_SUSPEND_MODE:0} \
        -adv_options {TEMPR:COM} \
        -adv_options {VCCI_1.2_VOLTR:COM} \
        -adv_options {VCCI_1.5_VOLTR:COM} \
        -adv_options {VCCI_1.8_VOLTR:COM} \
        -adv_options {VCCI_2.5_VOLTR:COM} \
        -adv_options {VCCI_3.3_VOLTR:COM} \
        -adv_options {VOLTR:COM}

    project_settings \
        -verilog_mode {SYSTEM_VERILOG} \
        -vhdl_mode {VHDL_2008}

    set orig_dir [pwd]
    cd $repo_root
    set src_rc [catch {
        foreach src $design_sources {
            set src_path [expr {[file pathtype $src] eq "relative" ? [file join $repo_root $src] : $src}]
            if {![file exists $src_path]} {
                error "Design source script not found: $src_path"
            }
            source $src_path
        }
    } src_err]
    cd $orig_dir
    if {$src_rc != 0} {
        return -code $src_rc $src_err
    }

    set_root -module $top_root
    generate_component -component_name $top_module -recursive 1
    build_design_hierarchy

    set imported_pdcs {}
    foreach pdc_name $io_pdc_files {
        set pdc_src [file join $io_pdc_dir $pdc_name]
        if {![file exists $pdc_src]} {
            puts "ERROR: IO PDC file not found: $pdc_src"
            return -code error
        }
        import_files -io_pdc $pdc_src
        set imported_path [file join $prj_dir "constraint" "io" $pdc_name]
        if {[file exists $imported_path]} {
            lappend imported_pdcs [file normalize $imported_path]
        }
    }

    derive_constraints_sdc

    set sdc_files {}
    foreach s [glob -nocomplain [file join $prj_dir "constraint" "*derived_constraints.sdc"]] {
        lappend sdc_files [file normalize $s]
    }

    if {$extra_sdc ne "" && [file exists $extra_sdc]} {
        import_files -sdc $extra_sdc
        set extra_imported [file join $prj_dir "constraint" [file tail $extra_sdc]]
        if {[file exists $extra_imported]} {
            lappend sdc_files [file normalize $extra_imported]
        }
    }

    catch { run_tool -name {CONSTRAINT_MANAGEMENT} }

    set_tool_constraints "SYNTHESIZE"   $top_root $top_module $sdc_files
    set_tool_constraints "VERIFYTIMING" $top_root $top_module $sdc_files
    set pr_files [concat $sdc_files $imported_pdcs]
    set_tool_constraints "PLACEROUTE"   $top_root $top_module $pr_files

    save_project
    puts "INFO: Project '$prj_name' created with root '$top_root' in $prj_dir"
}

# Do NOT call open_project before deleting on Windows (avoids locking .prjx handle!)
set do_clean [expr {$overwrite_prj || $force_clean}]

if {[file exists $prjx_file]} {
    if {$do_clean} {
        puts "INFO: Clean rebuild requested; removing $prj_dir"
        catch { close_project -save 0 }
        after 250
        file delete -force $prj_dir
        create_and_wire_project
    } else {
        puts "INFO: Opening existing project: $prjx_file"
        open_project -file $prjx_file
    }
} else {
    if {[file exists $prj_dir]} {
        file delete -force $prj_dir
    }
    create_and_wire_project
}

switch -- $run_mode {
    "CREATE" {
        catch { do_export_firmware }
        save_project
    }
    "EXPORT_FIRMWARE" {
        do_export_firmware
        save_project
    }
    "SYNTHESIZE" {
        run_stage "SYNTHESIZE"
        save_project
    }
    "PLACE_AND_ROUTE" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        save_project
    }
    "VERIFY_TIMING" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        run_stage "VERIFYTIMING"
        save_project
    }
    "BITFILE" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        run_stage "VERIFYTIMING"
        if {[catch { run_stage "GENERATEPROGRAMMINGDATA" }]} {
            run_stage "GENERATE_FPGA_ARRAY_DATA"
        }
        catch { run_stage "GENERATEPROGRAMMINGFILE" }
        do_export_firmware
        save_project
    }
    "PROGRAM" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        run_stage "PROGRAMDEVICE" {prog_action:PROGRAM}
        do_export_firmware
        save_project
    }
    "ALL" {
        run_stage "SYNTHESIZE"
        run_stage "PLACEROUTE"
        run_stage "VERIFYTIMING"
        if {[catch { run_stage "GENERATEPROGRAMMINGDATA" }]} {
            run_stage "GENERATE_FPGA_ARRAY_DATA"
        }
        catch { run_stage "GENERATEPROGRAMMINGFILE" }
        run_stage "PROGRAMDEVICE" {prog_action:PROGRAM}
        do_export_firmware
        save_project
    }
}

puts "INFO: Completed '$prj_name' in mode '$run_mode'"
