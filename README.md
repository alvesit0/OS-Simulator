# OS-Simulator 🖥️⚙️

A complete Operating System and Computer Architecture simulator written in pure C. This project simulates the fundamental interaction between hardware components (CPU, MMU, Main Memory, Buses) and an Operating System managing processes, memory allocation, and hardware interrupts.

## 🚀 Key Features

### Hardware Simulation
* **Processor (CPU):** Simulates the Fetch-Decode-Execute cycle. Includes a set of registers (PC, Accumulator, IR, MAR, MBR, PSW, Register A, Register B) and handles execution modes like User vs. Protected/Privileged mode.
* **Memory Management Unit (MMU):** Handles logical to physical address translation using Base and Limit registers, and enforces memory protection.
* **Main Memory:** Simulated as an array of memory cells accessed via simulated read/write operations.
* **Buses:** Simulates Data, Address, and Control buses for communication between the CPU, MMU, and Main Memory.
* **Interrupts & Exceptions:** Hardware-level support for clock interrupts, system calls (TRAP), and exceptions like invalid memory access or invalid instructions.

### Operating System Features
* **Process Management:** Complete Process Control Block (PCB) implementation with state transitions: NEW, READY, EXECUTING, BLOCKED, and EXIT.
* **Scheduling:** Features a Long-Term Scheduler (LTS) for process admission and memory allocation, alongside a Short-Term Scheduler (STS) for priority-based process execution.
* **Memory Management:** Implements contiguous memory allocation utilizing a partition table mechanism and handles memory releasing upon process termination.
* **System Calls:** Supports basic kernel-level operations including process sleeping management and system call handling routines.
* **Clock & Wrapper Integration:** Employs wrapper functions to automatically trigger clock updates during instruction fetching and interrupt logic executions.

## 🛠️ Compilation and Setup

This simulator is written in standard C and can be compiled easily using `gcc`.

```bash
# Clone the repository
git clone https://github.com/yourusername/os-simulator.git
cd os-simulator

# Compile all the source files
gcc *.c -o simulator
```

## 💻 Usage

The simulator is executed from the command line, accepting configuration options followed by the target programs to execute and their respective arrival times.

**Basic Syntax:**
```bash
./simulator [options] <program1> [arrivalTime] [<program2> [arrivalTime] ...]
```

### Examples

**1. Run a single program immediately:**
```bash
./simulator my_program
```

**2. Run multiple programs with specific arrival times:**
```bash
./simulator program_A 0 program_B 5 program_C 10
```

**3. Run with specific debug sections enabled:**
```bash
./simulator --debugSections=h,i,s my_program
```

### Available Configuration Options
Options must be placed *before* the program names and formatted as `--optionName=value`.

* `--initialPID=int`: Sets the starting Process ID for the simulation.
* `--endSimulationTime=int`: Forces the simulation to terminate at a specific clock tick.
* `--debugSections=string`: Comma-separated list of execution sub-systems to track during debugging.
* `--intervalBetweenInterrupts=int`: Configures the frequency of the hardware clock interrupts.
* `--memConfigFile=string`: Specifies a custom memory partition configuration file to load.

## 📂 Project Structure

* `Simulator.c`: Main entry point, command-line option parsing, and system boot initialization.
* `Processor.c` / `ProcessorBase.c`: CPU core logic, register definitions, instruction cycle loop, and interrupt management.
* `OperatingSystem.c` / `OperatingSystemBase.c`: Core kernel logic including schedulers, PCB management, system calls, and partition configuration.
* `MMU.c`: Memory Translation Unit logic, limit checks, and hardware exception raising.
* `MainMemory.c`: RAM simulation array along with its internal MAR, MBR, and Control registers.
* `Wrappers.c`: Linker wrappers designed to intercept the instruction cycle and keep the system clock updated.
* `Messages.c`: Logger utility responsible for loading and formatting internal system debug messages.

## 📝 License
This project is open-source and available under the [MIT License](LICENSE).

## 👤 Author

* **Adrián Alves** - *Main Developer*
* **GitHub:** [@alvesit0](https://github.com/alvesit0)
* **LinkedIn:** [Adrián Alves](https://www.linkedin.com/in/adri%C3%A1n-alves-morales-044016141/)
* **Email:** adalvesmora@gmail.com