# Build Guide

Step-by-step instructions for building and running the FPGA image processing accelerator on the DE1-SoC.

## Prerequisites

Install the following before starting:

1. **Intel Quartus Prime 18.1 Standard Edition** with Cyclone V device support.
2. **Intel HLS Compiler (i++)** version 18.1 (ships with Quartus Prime 18.1).
3. **Visual Studio 2010 Professional** (the Intel HLS Compiler 18.1 on Windows depends on VS2010's toolchain).
4. **Nios II Command Shell** (installed as part of Quartus Prime, used to invoke `i++`, `quartus_sh`, etc.).

Hardware needed:
- Terasic DE1-SoC board
- USB cable (for USB-Blaster II JTAG programming)
- VGA monitor and cable

## Step 1: Obtain the DE1-SoC VIP Demonstration Design

Intel provides a Video and Image Processing (VIP) demonstration design for the DE1-SoC. This project builds on top of that design.

1. Download the DE1-SoC VIP demonstration design from Terasic's resource page or Intel's FPGA design examples.
2. Extract it to a working directory. The project folder should contain `DE1_SoC_VIP_TV.qpf`, `DE1_SoC_VIP_TV.qsf`, and a `DE1_SoC_VIP_Qsys.qsys` file.
3. Open `DE1_SoC_VIP_TV.qpf` in Quartus Prime 18.1 and confirm it compiles successfully for the 640x480 resolution variant. Program the board and verify that the default VIP pipeline produces a live video output on the VGA monitor.

Your directory should look something like:
```
DE1-with-HLS/
├── DE1-HLS-filt_W/
│   └── DE1_SoC_VIP_TV_640x480_W/
│       ├── DE1_SoC_VIP_TV.qpf
│       ├── DE1_SoC_VIP_TV.qsf
│       ├── DE1_SoC_VIP_TV.sdc
│       ├── DE1_SoC_VIP_Qsys.qsys
│       ├── DE1_SoC_VIP_TV.v
│       └── output_files/
│
└── HLS/
    └── filters/
        └── filters.cpp
```

## Step 2: Compile the HLS Kernel

1. Open the **Nios II Command Shell** (Start Menu → Intel FPGA → Nios II Command Shell).

2. Navigate to the HLS source directory:
   ```bash
   cd C:/Users/<your-username>/path/to/HLS/filters
   ```

3. Run the Intel HLS compiler:
   ```bash
   i++ -march="Cyclone V" --simulator none -v -o filters filters.cpp
   ```

   Flags explained:
   - `-march="Cyclone V"` targets the Cyclone V device family.
   - `--simulator none` skips testbench simulation generation (not needed for hardware deployment).
   - `-v` enables verbose output.
   - `-o filters` names the output project.

4. On success, this creates a `filters.prj/` directory. The key output is:
   ```
   filters.prj/
   └── components/
       └── filters/
           ├── filters.qsys           ← Platform Designer IP definition
           ├── filters_inst.v          ← Verilog instantiation stub
           ├── filters_internal.v      ← Generated RTL
           ├── filters_internal_hw.tcl ← IP-XACT / TCL description
           └── interface_structs.v     ← Interface type definitions
   ```

5. Open the HLS report (`filters.prj/reports/report.html` in a browser) and verify:
   - The main loop (`filters.B2`) shows **Pipelined: Yes** and **II: ~1**.
   - All inner loops are marked "Fully unrolled by #pragma unroll".
   - The estimated resource usage table shows ALUTs ~8005, FFs ~13235, RAMs 30, DSPs 3.5.
   - Compile Warnings: None.

## Step 3: Integrate the HLS Component into Platform Designer

1. Open the Quartus project (`DE1_SoC_VIP_TV.qpf`) in Quartus Prime 18.1.

2. Launch **Platform Designer** (Tools → Platform Designer) and open `DE1_SoC_VIP_Qsys.qsys`.

3. Add the HLS IP search path:
   - Go to **Tools → Options → IP Search Path**.
   - Add the path to your HLS component:
     ```
     C:/Users/<your-username>/path/to/HLS/filters/filters.prj/components
     ```
   - Click **Finish**.

4. Add the `filters` component to the system:
   - In the IP Catalog (left panel), search for "filters" under the HLS category.
   - Double-click to add it to the system.

5. Wire the component into the VIP chain. The `filters` block should sit between two bridge components:

   ```
   ... → Timing Adapter → VIP-to-RAW Bridge → filters → RAW-to-VIP Bridge → Frame Buffer → ...
   ```

   Connect the following:
   - **Clock**: `filters.clock` → same PLL output as the VIP chain (pll_0 general[1], 100 MHz).
   - **Reset**: `filters.reset` → same reset domain as the VIP chain.
   - **Avalon-ST input** (`filters.a`): connect to `video_bridge_vip_to_raw_bridge_0.avalon_vip_to_raw_source`.
   - **Avalon-ST output** (`filters.b`): connect to `video_bridge_raw_to_vip_bridge_0.avalon_raw_to_vip_sink`.

6. Verify stream settings on the bridges:
   - BitsPerSymbol: **8**
   - SymbolsPerBeat: **3** (RGB 8:8:8, one pixel per beat)

7. Click **Generate HDL** (bottom right). Platform Designer will generate the Qsys system and update the Quartus project.

## Step 4: Compile the Full Quartus Project

1. Back in Quartus Prime, run a full compilation:
   - **Processing → Start Compilation**, or from the Nios II Command Shell:
     ```bash
     cd C:/path/to/DE1_SoC_VIP_TV_640x480_W
     quartus_sh --flow compile DE1_SoC_VIP_TV
     ```

2. Expected compilation time: approximately 10-11 minutes on a modern machine.

3. After compilation, check the following reports:
   - **Fitter Summary**: ALM usage should be ~23%, block memory ~9%, DSP blocks ~24%.
   - **Timing Analyzer (STA)**: All clocks should show positive slack. The pixel processing clock (general[1]) should achieve Fmax > 100 MHz.
   - **Flow Summary**: Status should be "Successful".

## Step 5: Program the Board

1. Connect the DE1-SoC to your PC via USB (USB-Blaster II).
2. Connect a VGA monitor to the DE1-SoC's VGA port.
3. Power on the board.

4. Program the FPGA:
   - **Tools → Programmer** in Quartus, or:
     ```bash
     quartus_pgm -m jtag -o "p;output_files/DE1_SoC_VIP_TV.sof"
     ```

5. The VGA monitor should display the edge-detected video output. You should see:
   - White edges on a black background for high-contrast regions.
   - Stable output with no frame tearing or flickering.
   - Real-time response to changes in the video input.

## Troubleshooting

**No video output after programming:**
- Check that the USB-Blaster II is detected (`jtagconfig` in the Nios II Command Shell).
- Verify the VGA cable is connected and the monitor is set to the correct input.
- Confirm the `.sof` file was generated (check `output_files/`).

**Timing failure on general[1] clock:**
- Enable aggressive performance optimisation: Assignments → Settings → Compiler Settings → set Optimisation Mode to "Aggressive Performance".
- Enable Physical Synthesis options (combo logic and register retiming).
- Increase Placement Effort Multiplier to 4.0.

**Platform Designer cannot find the filters component:**
- Double-check the IP Search Path. It should point to the `components` directory (not `components/filters`).
- Re-run the HLS compilation if the `.prj` directory is missing or incomplete.

**HLS compilation fails:**
- Ensure Visual Studio 2010 Professional is installed (not Express, not a newer version).
- Run `i++` from the Nios II Command Shell, not from a regular command prompt.
- Check that the `-march` flag matches your target device family.
