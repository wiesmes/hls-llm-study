# Batch-mode Vitis HLS run. No GUI, ever.
#
#   Usage (called by the Makefile, which sets these environment variables):
#   HLS_TOP HLS_SRC HLS_TB HLS_PART HLS_PERIOD HLS_PROJ
#   vitis-run --mode hls --tcl scripts/run_hls.tcl

set top      $::env(HLS_TOP)
set src      $::env(HLS_SRC)
set tb       $::env(HLS_TB)
set part     $::env(HLS_PART)
set period   $::env(HLS_PERIOD)
set proj_dir $::env(HLS_PROJ)

# Make supplies absolute paths. Do not normalize them: this Vitis Tcl runtime
# incorrectly drops the Desktop directory during normalization.
foreach path [list $proj_dir $src $tb [info script]] {
    if {[file pathtype $path] ne "absolute"} { error "Expected absolute path: $path" }
}
puts "Resolved project: $proj_dir"
puts "Resolved kernel: $src"
puts "Resolved testbench: $tb"
puts "Resolved Tcl script: [info script]"
open_component -reset $proj_dir -flow_target vivado
set_top $top
# These flags are applied to both design and testbench.
set flags "-DN=$::env(HLS_N)"
switch -- $::env(HLS_DTYPE) {
    int8 { append flags " -DGEMM_INPUT_INT8=1" }
    int16 { }
    default { error "HLS_DTYPE must be int8 or int16" }
}
add_files -cflags $flags $src
add_files -tb -cflags $flags $tb
set_part $part
create_clock -period $period -name default

# Disable auto-pipelining (default threshold is 64: any inner loop with
# trip count <= 64 gets pipelined for free). With this at 0, only pragmas
# written in the source take effect, so every CSV row reflects the code
# and nothing the tool added on its own. The gemm_naive row was recorded
# before this line existed; gemm_unopt is the same source with it.

if {$::env(HLS_VITIS_DEFAULT) ne "1"} {
    config_compile -pipeline_loops 0
}

# 1. Correctness gate.
csim_design

# 2. Synthesis.
csynth_design

close_component
exit