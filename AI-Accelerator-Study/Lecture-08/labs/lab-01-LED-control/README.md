# Lab 01 – LED Control on ZC706

**IC Design Research Lab | AI Accelerator Study**  
**Lecture 08 – Zynq PS + PL & AXI Basics**

## 1. Objective

Control four LEDs on the ZC706 evaluation board from the ARM Cortex-A9 Processing System (PS) through a custom AXI4-Lite IP in the Programmable Logic (PL). The software accesses the IP registers through the Linux UIO interface using C or Python.

## 2. LED Blink Demonstration

<p align="center">
  <img src="./Video/LED_Blink_on_ZC706.gif" width="400">
</p>

<p align="center">
  <em>LED blinking demonstration on ZC706.</em>
</p>

[Watch original video (MP4)](./Video/LED_Blink_on_ZC706.mp4)

The demonstration shows LED blinking on the ZC706 board. Click the link to open the recorded video.

## 3. System Architecture

![ZC706 PS–PL LED control architecture](./Figures/system_architecture.png)

The ARM Cortex-A9 application accesses the custom AXI4-Lite IP through Linux UIO and memory-mapped I/O. The four least significant bits of `slv_reg0` control the board LEDs.

[LaTeX/TikZ source](./Figures/system_architecture.tex)

## 4. Hardware and Software Environment

| Component | Configuration |
| --- | --- |
| Evaluation board | ZC706 – Zynq-7000 |
| FPGA design tool | Vivado 2026.1 |
| Operating system | PetaLinux 2023.2 |
| C compiler | GCC Native 13.3.0 |
| Python | Python 3.12.16 |
| Bus interface | AXI4-Lite, 32-bit data |
| Base address | `0x40000000` |
| Address range | 64 KiB (`0x10000`) |
| UIO device name | `MY_IP` |
| LED register offset | `0x00` |

## 5. Directory Structure

```text
lab-01-LED-control/
├── Bitstream/      # FPGA configuration files
├── C/              # C implementation
├── Figures/        # Architecture diagram and TikZ source
├── Python/         # Python implementation
├── Video/          # Hardware demonstration
├── Vivado/         # FPGA hardware design project
└── README.md
```

| Directory | Description |
| --- | --- |
| [Bitstream](./Bitstream/) | FPGA configuration files |
| [C](./C/) | LED control using C |
| [Figures](./Figures/) | System architecture and LaTeX/TikZ source |
| [Python](./Python/) | LED control using Python |
| [Video](./Video/) | Recorded LED blink demonstration |
| [Vivado](./Vivado/) | Vivado hardware design project |
| [Common resources](../common/) | Shared FPGA driver and Device Tree files |
| [Documentation](../docs/) | Laboratory documentation |

## 6. Running the Demonstration

Before running either implementation, ensure that the correct Lab 01 bitstream is loaded, the UIO device has the expected name and memory mapping, and the current user has read/write permission.

### C implementation

From the working directory on the board containing `LED_Control.c` and its required `common/` directory:

```sh
gcc -static -Wall -Wextra LED_Control.c -o main
./main -n 5
./main -b
```

### Python implementation

From the working directory on the board containing `LED_Control.py`:

```sh
python3 LED_Control.py
```

The Python blink example assumes the verified UIO device is `/dev/uio0`. If the assigned UIO index changes, update the device path accordingly.

Press `Ctrl+C` to stop blinking. GCC and Python are already configured on Board 01; verify their availability with `gcc --version` and `python3 --version` before running the programs.
