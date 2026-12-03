#include <regex>
#include <cstring>
#define MAX_ARGS 20
#include "vmtrace.h"


int main(int argc, char* argv[]) {

	bool quiet = false;
	bool verbose = false;
	policy p = p_fifo; //set policy mode to fifo by default
	char *args[MAX_ARGS]; //arguments to launch the program to monitor
	args[0] = (char *)"cal"; //default program in case one isnt provided 
	unsigned int max_alloc = 10; //max page allocations in the simulation
	std::regex prog_args(R"(-(p|n|v|q))"); //matches a vmtrace argument
	std::cmatch match;
	int i, j;

	for (i=1; i < argc; i++){ //iterate through command line args
		if (std::regex_match(argv[i], match, prog_args)) {
			char c = match[0].str()[1];
			if (c == 'p'){ //command to select replacement policy
				i++; //advance to next arg
				if (i == argc){ //make sure next arg exists
					std::printf("provide additional argument fifo|lru|clock|lfu after -p\n");
					return 1;
				}
				else {// set policy based on next arg
					if (!std::strcmp(argv[i], "fifo")){p = p_fifo;}
					else if (!std::strcmp(argv[i], "lru")){p = p_lru;}
					else if (!std::strcmp(argv[i], "clock")){p = p_clock;}
					else if (!std::strcmp(argv[i], "lfu")){p = p_lfu;}
					else{
						std::printf("provide additional argument fifo|lru|clock|lfu after -p\n");
						return 1;
					}
				}
			}
			if (c == 'n'){ //command to set maximum page allocations for process
				i++; //advance to next arg
				if (i == argc){//make sure next arg exists
					std::printf("provide maximum page allocation for process as a positive non-zero integer argument after -n\n");
					return 1;
				}
				else{
					max_alloc = atoi(argv[i]);
					if (max_alloc == 0){
						std::printf("provide maximum page allocation for process as a positive non-zero integer argument after -n\n");
						return 1;
					}
				}
			
			}
			if (c == 'v'){ verbose = true; }
			if (c == 'q'){ quiet = true; }
		}
		else {
    			// First non-vmtrace argument is the target program.
    			args[0] = argv[i]; // assign program name as first argument
    			++i;

    			int j = 1;
    			while (i < argc && j < MAX_ARGS - 1) {
        			args[j++] = argv[i++]; // get the remaining arguments
    			}
    			args[j] = nullptr; // set last argument as null
    			break;
		}
	}
	switch (p){ //call correct function to simulate policy
		case p_fifo:
			vmfifo(args, quiet, verbose, max_alloc);
			break;
		case p_lru: 
			vmlru(args, quiet, verbose, max_alloc);
			break;		
		case p_clock: 
			vmclock(args, quiet, verbose, max_alloc);
			break;
		case p_lfu: 
			vmlfu(args, quiet, verbose, max_alloc);
			break;
		default: 
			return 1;


	}
				
	return 0;
}


