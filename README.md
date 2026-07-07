# OS-Simulator 🖥️⚙️

A robust, low-level **Hardware and Operating System Simulator** written in pure C. 

This project simulates the complete lifecycle of a computer system, mapping the intricate hardware-software boundary. It features a fully operational simulated CPU (Fetch-Decode-Execute cycle), physical buses, a Memory Management Unit (MMU), and a custom OS Kernel managing real-time processes, priority scheduling, and hardware interrupts.

## 🚀 Key Features

### Hardware Architecture Simulation
* **CPU Core Logic:** Simulates a real processor execution loop driven by registers (PC, Accumulator, IR, MAR, MBR, PSW) supporting both User and Protected execution modes.
* **Memory Management Unit (MMU):** Handles logical-to-physical address translation via Base/Limit registers and raises hardware exceptions upon illegal memory access.
* **System Buses & RAM:** Fully simulated Control, Address, and Data buses coordinating data transfer between the CPU and a structured Main Memory array.
* **Hardware Interrupts:** Native handling of hardware-level clock interrupts, exceptions (invalid instructions/addresses), and software TRAPs.

### Operating System & Kernel Features
* **Process Management:** Complete Process Control Block (PCB) implementation with live state transitions (NEW, READY, EXECUTING, BLOCKED, EXIT).
* **Dual-Layer Scheduling:** * *Long-Term Scheduler (LTS):* Manages process admission and memory partition allocation.
  * *Short-Term Scheduler (STS):* A priority-based dispatcher handling process preemption and context switching.
* **Memory Allocation:** Implements a contiguous memory partition mechanism, dynamically tracking allocated blocks and freeing resources upon process termination.
* **System Call Interface:** Kernel-level routine handlers managing hardware synchronization, sleep states, and process lifecycles.

## 💻 Technical Highlights

This simulator showcases advanced low-level programming practices and a deep understanding of systems engineering:

* **Separation of Concerns:** Despite a flat file structure, the codebase strictly separates Hardware logic from Operating System kernel routines, making it highly readable.
* **Incremental Development:** Built through a disciplined architecture progressing from basic instruction processing to advanced concurrent memory management.
* **Pointer & Memory Rigor:** Developed in pure C, utilizing precise memory mapping (`memcpy`), bitwise operations for register status masks, and strict resource management.
* **Hardware-Linked Tracking:** Employs precise execution wrappers (`Wrappers.c`) to automatically trigger clock updates during instruction fetches and interrupt routines, maintaining execution synchronicity.

## 🛠️ Quick Start

Compile the entire simulation environment using any standard C compiler (`gcc`):

```bash
# Clone the repository
git clone [https://github.com/alvesit0/os-simulator.git](https://github.com/alvesit0/os-simulator.git)
cd os-simulator

# Compile all source files in the root directory
gcc *.c -o simulator

# Run a simulation program (Example: running a script immediately)
./simulator my_program
```

### Advanced Usage Examples
```bash
# Run multiple programs specifying custom arrival clock ticks
./simulator program_A 0 program_B 5 program_C 10

# Run with target debug subsystems enabled (e.g., hardware, interrupts, schedulers)
./simulator --debugSections=h,i,s my_program
```

## 📂 Architecture Overview

The project relies on a flat directory structure where files are logically grouped by their systemic domain:

* **Core Engine:** * `Simulator.c`: Main entry point and boot initialization.
  * `Wrappers.c`: Linker wrappers intercepting execution to sync the system clock.
* **Hardware Simulation:** * `Processor.c` / `ProcessorBase.c`: CPU instruction cycles and register arrays.
  * `MainMemory.c` & `MMU.c`: RAM buffers and memory boundary validation.
* **Operating System Kernel:** * `OperatingSystem.c` / `OperatingSystemBase.c`: PCB structs, LTS/STS schedulers, partition tables, and interrupt vectors.
* **Utilities:** * `Messages.c`: Logger utility for formatting internal system debug messages.

## 👤 Author

* **Adrián Alves** - *Main Developer*
* **GitHub:** [@alvesit0](https://github.com/alvesit0)
* **LinkedIn:** [Adrián Alves](https://www.linkedin.com/in/adri%C3%A1n-alves-morales-044016141/)
* **Email:** adalvesmora@gmail.com
* **Game Portfolio:** [alvesito.itch.io](https://alvesito.itch.io)

## 📝 License
This project is open-source and available under the [MIT License](LICENSE).