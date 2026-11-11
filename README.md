codexion

The 'main' file at root calls the function 'parser', who only checks if the argument given in the comand line is valid.
After that, the main function inits the validated data, and then the run functions is called.

The 'run' functions allocates memory for the coders and dongles, also call their 'init' functions
	who inits their values, after that calls the manager routine.
	init.c: this file have the functions who initializes the coders, dongles and the manager with their default values.

Manager routine functions: the manager_routine functions is responsable to create the 'monitor' thread and the coders
	threas, also join al the threads. The join function tells the "main" wich is also a thread to wait till the threads
	that we create ends.
	Functions that we call in the manager_routine.c: 'monitor_routine', 'stop_simulation', 'destroy_mutex', 'create_coders',
	'analyze' and 'destroy_priority_queue'.

		monitor_routine: is the thread responsable to watch if a coder has burned, the function runs while the 'burned' flag
		in the manager struct is off, the loop is simple we run over the list of coders and check if one burned (burned
		conssists in a coder not doing the compile action in the given time), if burned, we activate the flag stop_simulation
		in the manager struct, also the flag 'burned' at the burned coder.

		stop_simulation: marks the flag stop in manager so all the threads can ends their execution and broad_casts for all
		waiting threads wake up.

		destroy_mutex: destroy the dongles mutexes and the maneger mutexes.

		create_coders: create the coders threads and return the number of created coders, if fail to create a coder, activate
		the flag 'stop' in the manager struct.

		analyze: prints at the terminal how many coders finished compiling the amout required, and the elapsed time, also prints
		the id of a burned coder.

		destroy_priority_queue: destoys the cond and the mutex of the priority_queue struct, also frees the allocated memory for
		the heap, and sets the values of the struct as zero.

The project now runs by the coders thread wich will run till the amout of compile requireds have been achieve or the manager stops.

	coder_routine: first of all we check if only has one coder, if so we treated as an especial case, why? because if we only have
	one coder that means that we have only one dongle, so we can't compile, the subject is not clear about this so I let it runs till
	burns out. For the others cases we run till the coder finishes to compile the amout required or the manager spot a coder burned.
	In this loop we call 'compile', 'debug', and 'refactor' actions. After the loop ends we check if the coder burned out and if it
	achieve the amout of compiles necessary, if so we mark the coder as finished.

	The actions performed by the coder are: 'compile', 'debug' and 'refactor'.

	compile: The compile function returns (1) if succeeds, (0) otherwise. It wll fails in two cases, fist of then is if it can't
	take a dongle to compile. So first of all we try to acquire the dongles with the 'acquire_dongles' function.

	acquire_dongles: the functions has a special work who eliminats a deadlock. The deadlock occours when 'all' the coders lock their
	own dongle and waits for the others dongles, it occours because all the threads are doing the same, so no one have two dongles,
	to break that cicle we aways try to lock the coder with the smaller id, it breaks the loop, how? the last one who needs the first
	one cant lock because the first thread already locked then, so it cant lock and waits. The 'acquire_dongles' calls  'wait_dongles'.

	wait_dongles: