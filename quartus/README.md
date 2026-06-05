# Quartus Project Files

The full Quartus project is not included in this repository for two reasons:

1. **Size.** The generated IP, database, and incremental compilation directories run into hundreds of megabytes.
2. **Licensing.** Intel's Video and Image Processing (VIP) IP cores are distributed under Intel's FPGA IP license and should not be redistributed.

## How to Recreate the Project

1. Download the **DE1-SoC VIP TV Demonstration Design** from Terasic's website (select the 640x480 variant for Quartus 18.1).
2. Extract the project to this directory.
3. Follow the integration steps in [`../docs/build-guide.md`](../docs/build-guide.md) to add the HLS `filters` component into the Platform Designer system.

## Expected Project Structure

After setup, this directory should contain:

```
quartus/
├── DE1_SoC_VIP_TV.qpf          ← Quartus project file
├── DE1_SoC_VIP_TV.qsf          ← Quartus settings (device: 5CSEMA5F31C6N)
├── DE1_SoC_VIP_TV.sdc          ← Timing constraints
├── DE1_SoC_VIP_TV.v            ← Top-level Verilog
├── DE1_SoC_VIP_Qsys.qsys      ← Platform Designer system
├── output_files/                ← Generated bitstream (.sof)
├── db/                          ← Quartus database (generated)
└── incremental_db/              ← Incremental compile cache (generated)
```

## Key Quartus Settings

These non-default assignments are applied in `DE1_SoC_VIP_TV.qsf` for timing closure:

- `OPTIMIZATION_MODE = "Aggressive Performance"`
- `OPTIMIZATION_TECHNIQUE = Speed`
- `PHYSICAL_SYNTHESIS_COMBO_LOGIC = On`
- `PHYSICAL_SYNTHESIS_REGISTER_RETIMING = On`
- `PLACEMENT_EFFORT_MULTIPLIER = 4.0`
- `ROUTER_TIMING_OPTIMIZATION_LEVEL = MAXIMUM`
- `FITTER_EFFORT = "Standard Fit"`
