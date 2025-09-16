#include "OperatingSystem.h"
#include "OperatingSystemBase.h"
#include "MMU.h"
#include "Processor.h"
#include "Buses.h"
#include "Heap.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>

// Functions prototypes
void OperatingSystem_PCBInitialization(int, int, int, int, int);
void OperatingSystem_MoveToTheREADYState(int);
void OperatingSystem_Dispatch(int);
void OperatingSystem_RestoreContext(int);
void OperatingSystem_SaveContext(int);
void OperatingSystem_TerminateProcess();
int OperatingSystem_LongTermScheduler();
void OperatingSystem_PreemptRunningProcess();
int OperatingSystem_CreateProcess(int);
int OperatingSystem_ObtainMainMemory(int, int);
int OperatingSystem_ShortTermScheduler();
int OperatingSystem_ExtractFromReadyToRun();
void OperatingSystem_HandleException();
void OperatingSystem_HandleSystemCall();

void OperatingSystem_PrintReadyToRunQueue();
void OperatingSystem_HandleClockInterrupt();
void OperatingSystem_MoveToTheBLOCKEDState();
int OperatingSystem_ComparePriority(int a, int b);
int OperatingSystem_GetExecutingProcessID();
void OperatingSystem_ReleaseMainMemory();

// ****** V1: EJERCICIO 10 ******
char * statesNames [5] = {"NEW", "READY", "EXECUTING", "BLOCKED", "EXIT"};

// ****** V1: EJERCICIO 11 ******
heapItem readyToRunQueue [NUMBEROFQUEUES][PROCESSTABLEMAXSIZE];
int numberOfReadyToRunProcesses[NUMBEROFQUEUES] = {0, 0};
char * queueNames [NUMBEROFQUEUES] = {"USER", "DAEMONS"};

// The process table
PCB processTable[PROCESSTABLEMAXSIZE];

// Address base for OS code in this version
int OS_address_base = PROCESSTABLEMAXSIZE * MAINMEMORYSECTIONSIZE;

// Identifier of the current executing process
int executingProcessID=NOPROCESS;

// Identifier of the System Idle Process
int sipID;

// Initial PID for assignation
int initialPID=PROCESSTABLEMAXSIZE-1;
char initialProgramName=' ';

// Begin indes for daemons in programList
int baseDaemonsInProgramList; 

// Array that contains the identifiers of the READY processes
//heapItem readyToRunQueue[PROCESSTABLEMAXSIZE];
//int numberOfReadyToRunProcesses=0;

// In OperatingSystem.c Exercise 5-b of V2
// Heap with blocked processes sort by when to wakeup
heapItem sleepingProcessesQueue[PROCESSTABLEMAXSIZE];
int numberOfSleepingProcesse;

// Variable containing the number of not terminated user processes
int numberOfNotTerminatedUserProcesses=0;

// ****** V2: Ejercicio 4 ******
int numberOfClockInterrupts = 0;

// In OperatingSystem.c Exercise 5-b of V2
// Heap with blocked processes sort by when to wakeup
heapItem sleepingProcessesQueue[PROCESSTABLEMAXSIZE];
int numberOfSleepingProcesses=0; 

char DAEMONS_PROGRAMS_FILE[MAXIMUMLENGTH]="teachersDaemons";

// Initial set of tasks of the OS
void OperatingSystem_Initialize(int daemonsIndex) {
	
	int i, selectedProcess;
	FILE *programFile; // For load Operating System Code
	programFile=fopen("OperatingSystemCode", "r");
	if (programFile==NULL){
		// Show red message "FATAL ERROR: Missing Operating System!\n"
		OperatingSystem_ShowTime(SHUTDOWN);
		ComputerSystem_DebugMessage(99,SHUTDOWN,"FATAL ERROR: Missing Operating System!\n");
		exit(1);		
	}

	// Obtain the memory requirements of the program
	int processSize=OperatingSystem_ObtainProgramSize(programFile);

	// Load Operating System Code
	OperatingSystem_LoadProgram(programFile, OS_address_base, processSize);
	
	// Process table initialization (all entries are free)
	for (i=0; i<PROCESSTABLEMAXSIZE;i++){
		processTable[i].busy=0;
	}
	// Initialization of the interrupt vector table of the processor
	Processor_InitializeInterruptVectorTable(OS_address_base+2);
		
	// Include in program list  all system daemon processes
	OperatingSystem_PrepareDaemons(daemonsIndex);
	
	ComputerSystem_FillInArrivalTimeQueue();
	OperatingSystem_PrintStatus();
	
	OperatingSystem_InitializePartitionTable();

	// Create all user processes from the information given in the command line
	OperatingSystem_LongTermScheduler();

	// // ****** V1: EJERCICIO 15 *******
	// // Se finaliza la función si el planificador a largo plazo es incapaz de crear
	// // ningún proceso de usuario.
	// int processCreated = OperatingSystem_LongTermScheduler();
	// if (processCreated == 0) {
	// 	OperatingSystem_ReadyToShutdown();
	// }

	if (numberOfNotTerminatedUserProcesses <= 0 && numberOfProgramsInArrivalTimeQueue <= 0)
	{
		if (executingProcessID == sipID)
		{
			OperatingSystem_TerminatingSIP();
			OperatingSystem_ShowTime(SHUTDOWN);
			ComputerSystem_DebugMessage(99, SHUTDOWN, "The system will shut down now...\n");
			return;
		}
		OperatingSystem_ReadyToShutdown();
	}
	
	if (strcmp(programList[processTable[sipID].programListIndex]->executableName,"SystemIdleProcess")) {
		// Show red message "FATAL ERROR: Missing SIP program!\n"
		OperatingSystem_ShowTime(SHUTDOWN);
		ComputerSystem_DebugMessage(99,SHUTDOWN,"FATAL ERROR: Missing SIP program!\n");
		exit(1);		
	}

	// At least, one user process has been created
	// Select the first process that is going to use the processor
	selectedProcess=OperatingSystem_ShortTermScheduler();

	// Assign the processor to the selected process
	OperatingSystem_Dispatch(selectedProcess);

	// Initial operation for Operating System
	Processor_SetPC(OS_address_base);
}

// The LTS is responsible of the admission of new processes in the system.
// Initially, it creates a process from each program specified in the 
// 			command line and daemons programs
int OperatingSystem_LongTermScheduler() {
  
	int PID, i,
		numberOfSuccessfullyCreatedProcesses=0;

	// for (i = 0; programList[i] != NULL && i < PROGRAMSMAXNUMBER ; i++) {
	while(OperatingSystem_IsThereANewProgram() == YES) {

		i = Heap_poll(arrivalTimeQueue, QUEUE_ARRIVAL, &numberOfProgramsInArrivalTimeQueue); 
		PID = OperatingSystem_CreateProcess(i);

		if (PID == NOFREEENTRY) {
			// ****** V1: EJERCICIO 4, Apartado b ******
			// Modified to show a DebugMessage
			OperatingSystem_ShowTime(ERROR);
			ComputerSystem_DebugMessage(103, ERROR, programList[i] -> executableName); 
		}
		if (PID == PROGRAMDOESNOTEXIST) {
			// ****** V1: EJERCICIO 5, Apartado b ******
			OperatingSystem_ShowTime(ERROR);
			ComputerSystem_DebugMessage(104, ERROR, programList[i] -> executableName, "it does not exist");
		} 
		if (PID == PROGRAMNOTVALID) {
			// ****** V1: EJERCICIO 5, Apartado c ******
			OperatingSystem_ShowTime(ERROR);
			ComputerSystem_DebugMessage(104, ERROR, programList[i] -> executableName, "invalid priority or size"); 
		}
		if (PID == TOOBIGPROCESS) {
			// ****** V1: EJERCICIO 6, Apartado b ******
			OperatingSystem_ShowTime(ERROR);
			ComputerSystem_DebugMessage(105, ERROR, programList[i] -> executableName); 
		}
		if (PID == MEMORYFULL)
		{
			// ****** V4: Ejercicio 6, Apartado d ******
			OperatingSystem_ShowTime(ERROR);
			ComputerSystem_DebugMessage(144, ERROR, programList[i] -> executableName);
		}
		if (PID >= 0) {
			numberOfSuccessfullyCreatedProcesses++;
			if (programList[i]->type==USERPROGRAM) {
				numberOfNotTerminatedUserProcesses++;
			}
			// Move process to the ready state
			OperatingSystem_MoveToTheREADYState(PID);
		}
	}
	
	// ****** V2: EJERCICIO 7, Apartado d ******
	if (numberOfSuccessfullyCreatedProcesses > 0) 
		OperatingSystem_PrintStatus();
	else if (numberOfNotTerminatedUserProcesses <= 0 && numberOfProgramsInArrivalTimeQueue == 0)
		OperatingSystem_ReadyToShutdown();
	// Return the number of succesfully created processes
	return numberOfSuccessfullyCreatedProcesses;
}


// This function creates a process from an executable program
int OperatingSystem_CreateProcess(int indexOfExecutableProgram) {
  
	int PID;
	int processSize;
	// int loadingPhysicalAddress;
	int priority;
	FILE *programFile;
	PROGRAMS_DATA *executableProgram=programList[indexOfExecutableProgram];

	// Obtain a process ID
	PID = OperatingSystem_ObtainAnEntryInTheProcessTable();

	// ****** V1: EJERCICIO 4, Apartado a ******
	// Modified to return NOFREEENTRY when the function can't find a free entry in the process table
	if (PID == NOFREEENTRY) {
		return NOFREEENTRY;
	}

	// Check if programFile exists
	programFile = fopen(executableProgram->executableName, "r");
	// ****** V1: EJERCICIO 5, Apartado b ******
	// Modified to return PROGRAMDOESNOTEXIST when a program with the given name is not found
	if (programFile==NULL){
		return PROGRAMDOESNOTEXIST;
	}

	// Obtain the memory requirements of the program
	processSize = OperatingSystem_ObtainProgramSize(programFile);	
	// Obtain the priority for the process
	priority = OperatingSystem_ObtainPriority(programFile);
	// ****** V1: EJERCICIO 5, Apartado c ******
	// Modified to return PROGRAMNOTVALID when either the values for size or priority are not found
	if (processSize==PROGRAMNOTVALID || priority == PROGRAMNOTVALID){
	    return PROGRAMNOTVALID;
	}

	// Obtain enough memory space
 	int p = OperatingSystem_ObtainMainMemory(processSize, PID);
	if (p < 0) {
	    return p;
	}

	// ****** V4: Ejercicio 6 apartado c ******
	OperatingSystem_ShowTime(SYSMEM);
	ComputerSystem_DebugMessage(142, SYSMEM, PID, programList[indexOfExecutableProgram] -> executableName, processSize);

	// Load program in the allocated memory
	int n = OperatingSystem_LoadProgram(programFile, partitionsTable[p].initAddress, processSize);

	// ****** V1: EJERCICIO 6, Apartado a ******
	// Modified to return TOOBIGPROCESS when the function fails to create a program bigger than the reserved size
	if (n == TOOBIGPROCESS) {
	    return n;
	}

	processTable[PID].programListIndex = indexOfExecutableProgram;

	// ****** V4: Ejercicio 7 ******
	OperatingSystem_ShowPartitionTable("before allocating memory");

	partitionsTable[p].PID = PID;

	// ****** V4: Ejercicio 6 apartado c ******
	OperatingSystem_ShowTime(SYSMEM);
	ComputerSystem_DebugMessage(143, SYSMEM, p, partitionsTable[p].initAddress,
						 partitionsTable[p].size, PID, executableProgram->executableName);

	// PCB initialization
	OperatingSystem_PCBInitialization(PID, partitionsTable[p].initAddress, processSize, priority, indexOfExecutableProgram);
	
	OperatingSystem_ShowPartitionTable("after allocating memory");

	// Show message "Process [PID] created from program [executableName]\n"
	OperatingSystem_ShowTime(INIT);
	ComputerSystem_DebugMessage(70, INIT, PID, executableProgram -> executableName);

	return PID;
}


// Main memory is assigned in chunks. All chunks are the same size. A process
// always obtains the chunk whose position in memory is equal to the processor identifier
int OperatingSystem_ObtainMainMemory(int processSize, int PID) {
	// ****** V4: Ejercicio 6 ******
	// Se elige una partición eligiendo la política del mejor ajuste: si hubiese varias, se debe
	// elegir la que empiece en una dirección de memoria más baja.
	int asigned = 0;
	int size = -1;

	int partitionFound = 0;
	int bestPartition = -1;
	
	for (int i = 0; i < PARTITIONTABLEMAXSIZE; i++)
	{
		// Buscamos entre todas las particiones
		if (partitionsTable[i].size >= processSize)
		{
			// Hemos encontrado una partición con el tamaño adecuado
			partitionFound = 1;
			// Si la partición no tiene un proceso asignado
			if (partitionsTable[i].PID == NOPROCESS) {
				// Si el tamaño es menor que el anterior o es la primera partición que encontramos
				if (partitionsTable[i].size < size || size == -1)
				{
					// Guardamos el tamaño
					size = partitionsTable[i].size;
					bestPartition = i;
					asigned = 1;
				}
				// Si el tamaño es igual al de la partición ya guardada
				else if (partitionsTable[i].size == size)
				{
					// Si hay varias, se elige la de DIRECCIÓN DE MEMORIA MÁS BAJA
					if (partitionsTable[i].initAddress == partitionsTable[bestPartition].initAddress)
					{
						size = partitionsTable[i].size;
						bestPartition = i;
						asigned = 1;
					}
				}
			}
		}
	}

	// Si el proceso cabe en alguna partición, pero todas las particiones con tamaño suficiente están ocupadas
	if (!asigned && partitionFound) 
		return MEMORYFULL;

	// Si el proceso solicita una cantidad de memoria superior a la de cualquier partición
	if (!asigned && !partitionFound) 
		return TOOBIGPROCESS;

	return bestPartition;

 	// if (processSize>MAINMEMORYSECTIONSIZE)
	// 	return TOOBIGPROCESS;
	
 	// return PID*MAINMEMORYSECTIONSIZE;
}


// Assign initial values to all fields inside the PCB
void OperatingSystem_PCBInitialization(int PID, int initialPhysicalAddress, int processSize, int priority, int processPLIndex) {

	processTable[PID].busy=1;
	processTable[PID].initialPhysicalAddress=initialPhysicalAddress;
	processTable[PID].processSize=processSize;
	processTable[PID].state=NEW;
	processTable[PID].priority=priority;
	processTable[PID].programListIndex=processPLIndex;
	// ****** V1: EJERCICIO 11 ******
	processTable[PID].queueID=programList[processPLIndex]->type;
	// Daemons run in protected mode and MMU use real address
	if (programList[processPLIndex]->type == DAEMONPROGRAM) {
		processTable[PID].copyOfPCRegister=initialPhysicalAddress;
		processTable[PID].copyOfPSWRegister= ((unsigned int) 1) << EXECUTION_MODE_BIT;
	} 
	else {
		processTable[PID].copyOfPCRegister=0;
		processTable[PID].copyOfPSWRegister=0;
		processTable[PID].copyOfAcummRegister=0;
	}
	// ****** V1: EJERCICIO 10, Apartado a ******
	// Added DebugMessage since this makes the function change to the NEW state
	// Only this function should have message 111, as it's the only case in which the process hasn't
	// had any other states
	OperatingSystem_ShowTime(SHORTTERMSCHEDULE);
	ComputerSystem_DebugMessage(111,SHORTTERMSCHEDULE,PID,programList[processTable[PID].programListIndex]->executableName, statesNames[processTable[PID].state]);
}


// Move a process to the READY state: it will be inserted, depending on its priority, in
// a queue of identifiers of READY processes
void OperatingSystem_MoveToTheREADYState(int PID) {
	int queue = processTable[PID].queueID;

	if (Heap_add(PID, readyToRunQueue[queue], QUEUE_PRIORITY, &numberOfReadyToRunProcesses[queue], PROCESSTABLEMAXSIZE)>=0) {
		// ****** V1: EJERCICIO 10, Apartado a ******
		// Added DebugMessage since this makes the process change to the READY state
		OperatingSystem_ShowTime(SHORTTERMSCHEDULE);
		ComputerSystem_DebugMessage(110, SHORTTERMSCHEDULE, PID,
			programList[processTable[PID].programListIndex] -> executableName,
			statesNames[processTable[PID].state], statesNames[READY]);

		processTable[PID].state=READY;

		// ****** V1: EJERCICIO 9, Apartado b ******
		// OperatingSystem_PrintReadyToRunQueue();
	} 
}


// The STS is responsible of deciding which process to execute when specific events occur.
// It uses processes priorities to make the decission. Given that the READY queue is ordered
// depending on processes priority, the STS just selects the process in front of the READY queue
int OperatingSystem_ShortTermScheduler() {
	
	int selectedProcess;

	selectedProcess=OperatingSystem_ExtractFromReadyToRun();
	
	return selectedProcess;
}


// Return PID of more priority process in the READY queue
int OperatingSystem_ExtractFromReadyToRun() {
  
	int selectedProcess=NOPROCESS;
	// ****** V1: EJERCICIO 11, Apartado c ******
	// We first check for user processes, as they have more priority
	// Each time Heap_poll is executed, if it extracts the element succesfully, the 
	// numberOfReadyToRunProcesses is reduced by one
	selectedProcess=Heap_poll(readyToRunQueue[USERPROCESSQUEUE], QUEUE_PRIORITY, 
		&numberOfReadyToRunProcesses[USERPROCESSQUEUE]);

	// If there are no more user processes left, we check for daemon programs
	if (selectedProcess == -1) 
	{
		selectedProcess = Heap_poll(readyToRunQueue[DAEMONPROGRAM], QUEUE_PRIORITY, 
			&numberOfReadyToRunProcesses[DAEMONPROGRAM]);
	}
	
	// Return most priority process or NOPROCESS if empty queue
	return selectedProcess; 
}


// Function that assigns the processor to a process
void OperatingSystem_Dispatch(int PID) {

	// The process identified by PID becomes the current executing process
	executingProcessID=PID;
	// ****** V1: EJERCICIO 10, Apartado a ******
	// Added DebugMessage since this makes the process change to the EXECUTING state
	OperatingSystem_ShowTime(SHORTTERMSCHEDULE);
	ComputerSystem_DebugMessage(110,SHORTTERMSCHEDULE,PID,
			programList[processTable[PID].programListIndex]->executableName, 
			statesNames[processTable[PID].state],
			statesNames[EXECUTING]);
	// Change the process' state
	processTable[PID].state=EXECUTING;
	// Modify hardware registers with appropriate values for the process identified by PID
	OperatingSystem_RestoreContext(PID);
}


// Modify hardware registers with appropriate values for the process identified by PID
void OperatingSystem_RestoreContext(int PID) {
  
	// New values for the CPU registers are obtained from the PCB
	Processor_CopyInSystemStack(MAINMEMORYSIZE-1,processTable[PID].copyOfPCRegister);
	Processor_CopyInSystemStack(MAINMEMORYSIZE-2,processTable[PID].copyOfPSWRegister);
	Processor_CopyInSystemStack(MAINMEMORYSIZE-3,processTable[PID].copyOfAcummRegister);
	
	// Same thing for the MMU registers
	MMU_SetBase(processTable[PID].initialPhysicalAddress);
	MMU_SetLimit(processTable[PID].processSize);
}


// Function invoked when the executing process leaves the CPU 
void OperatingSystem_PreemptRunningProcess() {

	// Save in the process' PCB essential values stored in hardware registers and the system stack
	OperatingSystem_SaveContext(executingProcessID);
	// Change the process' state
	OperatingSystem_MoveToTheREADYState(executingProcessID);
	// The processor is not assigned until the OS selects another process
	executingProcessID=NOPROCESS;
}


// Save in the process' PCB essential values stored in hardware registers and the system stack
// ****** V1: EJERCICIO 13 ******
// Es importante guardar estos valores para luego poder hacer uso de las interrupciones
void OperatingSystem_SaveContext(int PID) {
	
	// Load PC saved for interrupt manager
	processTable[PID].copyOfPCRegister=Processor_CopyFromSystemStack(MAINMEMORYSIZE-1);
	
	// Load PSW saved for interrupt manager
	processTable[PID].copyOfPSWRegister=Processor_CopyFromSystemStack(MAINMEMORYSIZE-2);
	
	// ****** V1: EJERCICIO 13, Apartado d ******
	// Sería necesario guardar una copia del registro acumulador
	processTable[PID].copyOfAcummRegister=Processor_CopyFromSystemStack(MAINMEMORYSIZE-3);
}


// Exception management routine
void OperatingSystem_HandleException() {
  
	// ****** V4: Ejercicio 2 ******
	switch (Processor_GetRegisterB())
	{
		case DIVISIONBYZERO:
			OperatingSystem_ShowTime(INTERRUPT);
			ComputerSystem_DebugMessage(140, INTERRUPT, executingProcessID, programList[processTable[executingProcessID].programListIndex] -> executableName, "division by zero");
			break;

		case INVALIDPROCESSORMODE:
			OperatingSystem_ShowTime(INTERRUPT);
			ComputerSystem_DebugMessage(140, INTERRUPT, executingProcessID, programList[processTable[executingProcessID].programListIndex] -> executableName, "invalid processor mode");
			break;

		case INVALIDADDRESS:
			OperatingSystem_ShowTime(INTERRUPT);
			ComputerSystem_DebugMessage(140, INTERRUPT, executingProcessID, programList[processTable[executingProcessID].programListIndex] -> executableName, "invalid address");
			break;

		// ****** V4: Ejercicio 3 ******
		case INVALIDINSTRUCTION:
			OperatingSystem_ShowTime(INTERRUPT);
			ComputerSystem_DebugMessage(140, INTERRUPT, executingProcessID, programList[processTable[executingProcessID].programListIndex] -> executableName, "invalid instruction");
	}

	// Show message "Process [executingProcessID] has generated an exception and is terminating\n"
	// OperatingSystem_ShowTime(SYSPROC);
	// ComputerSystem_DebugMessage(71,SYSPROC,executingProcessID,programList[processTable[executingProcessID].programListIndex]->executableName);
	
	OperatingSystem_TerminateProcess();

	// ****** V2: Ejercicio 7, Apartado c ******	
	OperatingSystem_PrintStatus();
}


// All tasks regarding the removal of the process
void OperatingSystem_TerminateProcess() {
  
	int selectedProcess;

	// ****** V1: EJERCICIO 10, Apartado a ******
	// Added DebugMessage since this makes the process change to the EXIT state
	OperatingSystem_ShowTime(SHORTTERMSCHEDULE);
  	ComputerSystem_DebugMessage(110,SHORTTERMSCHEDULE,executingProcessID,
		programList[processTable[executingProcessID].programListIndex]->executableName, 
		statesNames[processTable[executingProcessID].state],
		statesNames[EXIT]);
	processTable[executingProcessID].state=EXIT;
	
	if (programList[processTable[executingProcessID].programListIndex]->type==USERPROGRAM) 
		// One more user process that has terminated
		numberOfNotTerminatedUserProcesses--;
	OperatingSystem_ReleaseMainMemory();

	// If there are no more processes
	if (numberOfNotTerminatedUserProcesses == 0  && numberOfProgramsInArrivalTimeQueue <= 0) {
		// If the SystemIdleProcess(sipID) is executing, we terminate it
		if (executingProcessID==sipID) {
			// finishing sipID, change PC to address of OS HALT instruction
			OperatingSystem_TerminatingSIP();
			ComputerSystem_ShowTime(SHUTDOWN);
			ComputerSystem_DebugMessage(99,SHUTDOWN,"The system will shut down now...\n");
			return; // Don't dispatch any process
		}
		// Simulation must finish, telling sipID to finish
		OperatingSystem_ReadyToShutdown();
	}
	// Select the next process to execute (sipID if no more user processes)
	selectedProcess=OperatingSystem_ShortTermScheduler();

	// Assign the processor to that process
	OperatingSystem_Dispatch(selectedProcess);
}

// System call management routine
void OperatingSystem_HandleSystemCall() {
  
	int systemCallID, oldProcess, newProcess;
	int newPriority;
	int newProcessId;

	oldProcess = executingProcessID;
	newProcessId = processTable[oldProcess].queueID;
	newPriority = processTable[oldProcess].priority;

	newProcess = Heap_getFirst(readyToRunQueue[newProcessId], numberOfReadyToRunProcesses[newProcessId]);

	// Register A contains the identifier of the issued system call
	systemCallID=Processor_GetRegisterA();
	
	switch (systemCallID) {
		case SYSCALL_PRINTEXECPID:
			// Show message: "Process [executingProcessID] has the processor assigned\n"
			ComputerSystem_ShowTime(SYSPROC);
			ComputerSystem_DebugMessage(72,SYSPROC,executingProcessID,programList[processTable[executingProcessID].programListIndex]->executableName);
			break;

		case SYSCALL_END:
			// Show message: "Process [executingProcessID] has requested to terminate\n"
			ComputerSystem_ShowTime(SYSPROC);
			ComputerSystem_DebugMessage(73,SYSPROC,executingProcessID,programList[processTable[executingProcessID].programListIndex]->executableName);
			OperatingSystem_TerminateProcess();
			// ****** V2: EJERCICIO 7, Apartado b ******
			OperatingSystem_PrintStatus();
			break;
		// ****** V1: EJERCICIO 12 ******
		case SYSCALL_YIELD:
			// If there's at least one more process to run
			if (numberOfReadyToRunProcesses[newProcessId] > 0)
			{
				// Check for the most priority process that also has the same priority as current process
				if (newPriority == processTable[newProcess].priority) 
				{
					// We make the current process leave the cpu
					OperatingSystem_PreemptRunningProcess();
					// We set the process returned by the STS as the executing (dispatched) process
					OperatingSystem_Dispatch(OperatingSystem_ShortTermScheduler());
					ComputerSystem_ShowTime(SHORTTERMSCHEDULE);
					ComputerSystem_DebugMessage(115, SHORTTERMSCHEDULE, oldProcess, 
						programList[processTable[oldProcess].programListIndex] -> executableName,
						newProcess, 
						programList[processTable[newProcess].programListIndex] -> executableName);
					// ****** V2: EJERCICIO 7, Apartado a ******
					OperatingSystem_PrintStatus();
				}
				// If it doesn't have the same priority, nothing is done
			}
			break;

		case SYSCALL_SLEEP:
			// ****** V2: Ejercicio 5 apartado d ******
			// Move current process to the BLOCKED state
			OperatingSystem_MoveToTheBLOCKEDState();
			// Execute next process in queue
			OperatingSystem_Dispatch(OperatingSystem_ShortTermScheduler());
			// ****** V2: Ejercicio 5 apartado e ******
			OperatingSystem_PrintStatus();
			break;

		// ****** V4: Ejercicio 4 ******
		default:
			ComputerSystem_ShowTime(INTERRUPT);
			ComputerSystem_DebugMessage(141, INTERRUPT, executingProcessID, programList[processTable[executingProcessID].programListIndex] -> executableName, systemCallID);

			// ****** V4: Ejercicio 4 apartado b ******
			OperatingSystem_TerminateProcess();

			// ****** V4: Ejercicio 4 apartado c ******
			OperatingSystem_PrintStatus();
			break;
	}
}
	
//	Implement interrupt logic calling appropriate interrupt handle
void OperatingSystem_InterruptLogic(int entryPoint){
	switch (entryPoint){
		case SYSCALL_BIT: // SYSCALL_BIT=2
			OperatingSystem_HandleSystemCall();
			break;
		case EXCEPTION_BIT: // EXCEPTION_BIT=6
			OperatingSystem_HandleException();
			break;
		// ****** V2: EJERCICIO 2 ******
		case CLOCKINT_BIT: // CLOCKINT_BIT=9
			OperatingSystem_HandleClockInterrupt();
			break;
	}
}

// ****** V1: EJERCICIO 10 y 11 ******
void OperatingSystem_PrintReadyToRunQueue() {
	int queue;
	OperatingSystem_ShowTime(SHORTTERMSCHEDULE);
	ComputerSystem_DebugMessage(106, SHORTTERMSCHEDULE);	
	// There can be several queues, so we check the processes in each one.
	// User processes have to have more priority than system daemons
	for (queue = 0; queue < NUMBEROFQUEUES; queue++) {
		// Show the queue name (USER or DAEMONS)
		ComputerSystem_DebugMessage(109, SHORTTERMSCHEDULE, queueNames[queue]);
		int i;
		// Show all ready to run processes in a given queue
		for (i = 0; i < numberOfReadyToRunProcesses[queue] - 1 ; i++) {
			// readyToRunQueue[queue][i].info returns the PID, processTable[readyToRunQueue[queue][i].info].priority returns the priority
			ComputerSystem_DebugMessage(107, SHORTTERMSCHEDULE, readyToRunQueue[queue][i].info, processTable[readyToRunQueue[queue][i].info].priority);
		}
		// In case there's only one ready to run process, or in case we're in the last one of them
		if (numberOfReadyToRunProcesses[queue] != 0)
			ComputerSystem_DebugMessage(108, SHORTTERMSCHEDULE, readyToRunQueue[queue][i].info, processTable[readyToRunQueue[queue][i].info].priority);
		else 
			// If there are no more processes left
			ComputerSystem_DebugMessage(112, SHORTTERMSCHEDULE);	
	}
}

// In OperatingSystem.c Exercise 2-b of V2
void OperatingSystem_HandleClockInterrupt() { 
	numberOfClockInterrupts++;
	
	// ****** V2: Ejercicio 4 ******
	// Show that a clock interrupt has occured 
	OperatingSystem_ShowTime(INTERRUPT);
	ComputerSystem_DebugMessage(120, INTERRUPT, numberOfClockInterrupts);
	
	// Heap_getFirst returns the last item of a given queue, so by doing this we get
	// the sleepingProcess with the most priority without removing it from the heap
	int process = Heap_getFirst(sleepingProcessesQueue, numberOfSleepingProcesses);
	int counter = 0;

	// ****** V2: Ejercicio 6 apartado a ******
	// If whenToWakeUp equals the total amount of clock interrupts (and there exist sleeping processes)
	while (processTable[process].whenToWakeUp == numberOfClockInterrupts && numberOfSleepingProcesses > 0)
	{
		// Move said sleeping process to the ready state
		// Heap_poll does the same thing as Heap_getFirst, while also removing the
		// process from the queue
		OperatingSystem_MoveToTheREADYState(Heap_poll(sleepingProcessesQueue, QUEUE_WAKEUP, &numberOfSleepingProcesses));
		counter++;
		// Get the new most priority sleeping process
		process = Heap_getFirst(sleepingProcessesQueue, numberOfSleepingProcesses);
	}

	int newProcess = OperatingSystem_LongTermScheduler();

	// If at least one process has been moved to the READY state
	if (counter > 0 || newProcess > 0)
	{
		// Show system status
		OperatingSystem_PrintStatus();
		for (int i = 0; (i <= processTable[executingProcessID].queueID); i++)
		{
			// After moving the sleeping processes to the READY state, we have to check if the current
			// process is still the one with the most priority
			int p = Heap_getFirst(readyToRunQueue[i], numberOfReadyToRunProcesses[i]);
			// Returns 1 if first parameter's priority is bigger than second parameter's priority
			if (OperatingSystem_ComparePriority(p, executingProcessID))
			{
				// Message indicating that the current process will be thrown out of the processor
				OperatingSystem_ShowTime(SHORTTERMSCHEDULE);
				ComputerSystem_DebugMessage(121, SHORTTERMSCHEDULE, executingProcessID, programList[processTable[executingProcessID].programListIndex]->executableName, p, programList[processTable[p].programListIndex]->executableName);
				// The executing process leaves the CPU
				OperatingSystem_PreemptRunningProcess();
				// We execute the process with the most priority
				OperatingSystem_Dispatch(OperatingSystem_ShortTermScheduler());
				// ****** V2: Ejercicio 6 apartado d ******
				// Since the executing process has changed, we show it
				OperatingSystem_PrintStatus();
				break;
			}
		}
		OperatingSystem_PrintStatus();
	}
	else if (numberOfNotTerminatedUserProcesses <= 0 && numberOfProgramsInArrivalTimeQueue <= 0)
	{
		OperatingSystem_PrintStatus();
		OperatingSystem_ReadyToShutdown();
	}
	return;
}

// Función que compara la prioridad de dos procesos
int OperatingSystem_ComparePriority(int a, int b)
{
	if (processTable[a].queueID == USERPROCESSQUEUE && processTable[b].queueID == DAEMONSQUEUE)
		return 1;
	if (processTable[a].queueID == processTable[b].queueID && processTable[a].priority < processTable[b].priority)
		return 1;
	return 0;
}

// ****** V2: Ejercicio 5 apartado d ******
void OperatingSystem_MoveToTheBLOCKEDState()
{
	// First we save the essential values of the process, just in case something fails
	OperatingSystem_SaveContext(executingProcessID);
	
	// whenToWakeUp is obtained by adding the absolute value of the accumulator register
	// + the number of clock interrupts + 1
	processTable[executingProcessID].whenToWakeUp = abs(Processor_GetAccumulator()) + numberOfClockInterrupts + 1;

	// If the process has been added succesfully
	if (Heap_add(executingProcessID, sleepingProcessesQueue, QUEUE_WAKEUP, &numberOfSleepingProcesses, PROCESSTABLEMAXSIZE) >= 0)
	{
		// Set the executing process to BLOCKED
		processTable[executingProcessID].state = BLOCKED;
		processTable[executingProcessID].whenToWakeUp = abs(Processor_GetAccumulator()) + numberOfClockInterrupts + 1;

		// The process changes state, so we show it as a message
		OperatingSystem_ShowTime(SHORTTERMSCHEDULE);
		ComputerSystem_DebugMessage(110, SYSPROC, executingProcessID, programList[processTable[executingProcessID].programListIndex]->executableName, statesNames[2], statesNames[3]);
	} 
	else
	{
		// If the process couldn't be added
		OperatingSystem_RestoreContext(executingProcessID);
	}
}

int OperatingSystem_GetExecutingProcessID()
{
	return executingProcessID;
}

// ****** V4: Ejercicio 8 ******
void OperatingSystem_ReleaseMainMemory()
{
	for (int i = 0; i <= PARTITIONTABLEMAXSIZE; i++)
	{
		if (partitionsTable[i].PID == executingProcessID)
		{
			OperatingSystem_ShowPartitionTable("before releasing memory");
			partitionsTable[i].PID = NOPROCESS;
			OperatingSystem_ShowTime(SYSMEM);
			ComputerSystem_DebugMessage(145, SYSMEM, i, partitionsTable[i].initAddress, partitionsTable[i].size, executingProcessID,
				 programList[processTable[executingProcessID].programListIndex] -> executableName);
			OperatingSystem_ShowPartitionTable("after releasing memory");
			return;
		}
	}
}