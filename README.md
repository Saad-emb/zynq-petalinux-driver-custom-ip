# Zynq-7000 Custom IP: PetaLinux & Device Driver Implementation

![License](https://img.shields.io/badge/license-MIT-blue.svg)
![Platform](https://img.shields.io/badge/platform-Zynq--7000-red.svg)
![Board](https://img.shields.io/badge/board-Cora%20Z7--07S-green.svg)

This project demonstrates a complete **Hardware-Software Co-Design** workflow on the Xilinx Zynq-7000 SoC. It implements a custom Arithmetic Logic Unit (ALU) in the FPGA fabric (PL) and controls it via a custom Linux Device Driver running on the ARM processor (PS).

## 📂 Project Structure

```text
.
├── img/                # Screenshots
├── hardware/
│   ├── hls/                # High-Level Synthesis Source Code
│   │   ├── alu.cpp         # C++ Logic for the ALU
│   │   ├── alu.hpp         # Header file
│   │   ├── tb_alu.cpp      # Testbench
│   └── vivado/
│       └── project_alu.tcl # Script to recreate the Vivado Block Design
├── software/
│   └── device_driver/             # Linux Kernel Module
│       ├── simpMod.c       # Character Device Driver Source
│       └── Makefile        # Build script for the driver
├── os_config/
│   └── device_tree/
│       └── system-user.dtsi # Critical Device Tree fix for Zynq-7000S
└── README.md
```

## 🛠️ Prerequisites

* **Hardware:** Digilent Cora Z7-07S (Zynq XC7Z007S)
* **Software:** Xilinx Vitis HLS 2022.2+, Vivado 2022.2+, PetaLinux 2022.2

---

## 1. Hardware Design (HLS)

The design is defined in `hardware/hls/alu.cpp` and includes a matching C++ Testbench (`tb_alu.cpp`) for verification.
* **C Simulation:** Verified the logic correctness before synthesis.
* **Interface:** The C++ function arguments are mapped to an **AXI4-Lite Slave** interface via HLS pragmas, allowing the CPU to read/write registers.
### Register Map (Base: `0x43C00000`)

| Offset | Register | Description |
| :--- | :--- | :--- |
| **0x00** | `CTRL` | Control Signals (Start/Done) |
| **0x10** | `A` | Input Operand 1 |
| **0x18** | `B` | Input Operand 2 |
| **0x20** | `OP` | Operation (0=ADD, 1=SUB) |
| **0x28** | `RES` | Result Output |




## 2. System Integration (Vivado)

The system connects the Zynq Processing System (PS) to the ALU IP (PL) via an AXI Interconnect.



### Recreating the Project
1.  Open Vivado.
2.  Source the Tcl script located in `hardware/vivado/`:
    ```tcl
    source project_alu.tcl
    ```
3.  Generate the Bitstream and export the XSA (Hardware Handoff).

---

## 3. Operating System (PetaLinux)

The embedded Linux image is built using PetaLinux.

### Build Steps

1.  **Setup Environment**
    ```bash
    # Source your PetaLinux installation settings
    source <path-to-petalinux-installer>/settings.sh
    ```

2.  **Create Project**
    ```bash
    petalinux-create --type project --template zynq --name alu_linux
    cd alu_linux
    ```

3.  **Import Hardware**
    Point this to the folder containing your `.xsa` file (exported from Vivado).
    ```bash
    petalinux-config --get-hw-description <path-to-xsa-folder>
    ```

4.  **Create & Enable Driver Module**
    This creates the template for the kernel module.
    ```bash
    petalinux-create -t modules -n simpMod --enable
    ```
    *Note: After this step, replace the generated `simpMod.c` with the code in `software/driver/`.*

5.  **Build the Project**
    ```bash
    # Build just the module first to check for errors
    petalinux-build -c simpMod
    
    # Build the entire Linux system
    petalinux-build
    ```

6.  **Package Boot Image**
    Generates `BOOT.BIN` containing the bitstream, FSBL, and U-Boot.
    ```bash
    petalinux-package --boot --fpga --u-boot --force
    ```
## 4. Linux Device Driver

The custom Kernel Module (`simpMod`) is integrated into the PetaLinux build system. It uses a **Platform Driver** architecture to automatically find the hardware address from the Device Tree and a **Misc Device** interface to create a user-friendly file node.

### Features
* **Platform Driver:** Automatically probes the device from the Device Tree (`compatible = "xlnx,simple-alu-1.0"`).
* **Virtual Memory:** Uses `devm_ioremap_resource` to map the physical FPGA address (`0x43C00000`) to kernel space.
* **Misc Device:** Creates a simple character device interface at `/dev/tutdevice`.
* **File Operations:**
    * `write`: Parses strings (e.g., "10,20,+") and writes to hardware registers.
    * `read`: Reads the result register and returns it to the user.

### Loading the Driver
Since the driver was compiled as a PetaLinux module and enabled in the rootfs, it **automatically loads on startup**.

1.  **Boot the Board** and log in.
2.  **Verify Loading:**
    Check the kernel logs to confirm the driver probed successfully during boot:

    ```bash
    dmesg | grep "ALU"
    # Output should show: "ALU Driver Registered!"
    ```
    ![Dmesg Log Screenshot](img/kernel log.png)

## 5.Usage & Testing

Once the driver is loaded, you can interact with the hardware using standard Linux terminal commands.


### Example 1: Addition
![Addition Example](img/addition.png)
### Example 2: Substraction
![Substraction Example](img/substraction.png)

## 6.Future Work & Conclusion

This project serves as a foundational **Proof of Concept** to demonstrate the powerful synergy between Embedded Linux and FPGA logic.

While the ALU itself is simple, the architecture highlights significant advantages:
1.  **Device Driver Abstraction:** It demonstrates how hardware complexity can be hidden behind standard Linux file operations. This allows high-level software to utilize FPGA acceleration without needing to know physical addresses or register maps.
2.  **The Hybrid Advantage:** It combines the **flexibility** of the Linux OS (file systems, networking, multitasking) with the **parallel processing power** and determinism of the FPGA.

**Next Steps:**
The goal of this repository was to establish a robust Hardware-Software workflow. Future projects will utilize this same infrastructure (Linux Driver + Custom IP) to implement **more complex hardware algorithms** and real-world accelerators, leveraging the full potential of the Zynq SoC.

