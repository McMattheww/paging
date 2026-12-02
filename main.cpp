#include <iostream>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/errno.h>
#include <linux/ptrace.h>
#include <sys/user.h>
#include <regex>
#include <cstring>
#define MAX_ARGS 20

void FIFO();
void LRU();
void CLOCK();
void LFU();

enum mode { m_fifo, m_lru, m_clock, m_lfu };

bool quiet, verbose;
char *args[MAX_ARGS];
mode m;
unsigned int max_alloc;

int main(int argc, char* argv[]) {
	//parse command line args
	if (argc == 1) { 
		std::printf("Usage: \nvmtrace <vmtrace args> <program to simulate> <program args>\n");
		return 1; //need at least one arg to designate program to simulate, exiting
	}

	quiet = false;
	verbose = false;
	m = m_fifo;
	
	
	std::regex prog_args(R"(-(p|n|v|q))");
	std::cmatch match;
	int i, j;
	for (i=1; i < argc; i++){ //iterate through command line args
		if (std::regex_match(argv[i], match, prog_args)) {
			std::printf("command found\n");
			char c = match[0].str()[1];
			if (c == 'p'){ //command to select replacement policy
				i++; //advance to next arg
				if (i == argc){ //make sure next arg exists
					std::printf("provide additional argument fifo|lru|clock|lfu after -p");
					return 1;
				}
				else {// set policy based on next arg
					if (!std::strcmp(argv[i], "fifo")){m = m_fifo;}
					else if (!std::strcmp(argv[i], "lru")){m = m_lru;}
					else if (!std::strcmp(argv[i], "clock")){m = m_clock;}
					else if (!std::strcmp(argv[i], "lfu")){m = m_lfu;}
					else{
						std::printf("provide additional argument fifo|lru|clock|lfu after -p");
						return 1;
					}
				}
			}
			if (c == 'n'){ //command to set maximum page allocations for process
				i++; //advance to next arg
				if (i == argc){//make sure next arg exists
					std::printf("provide maximum page allocation for process as a positive non-zero integer argument after -n");
					return 1;
				}
				else{
					max_alloc = atoi(argv[i]);
					if (max_alloc == 0){
						std::printf("provide maximum page allocation for process as a positive non-zero integer argument after -n");
						return 1;
					}
					//set max_alloc to next arg
				}
			
			}
			if (c == 'v'){ verbose = true; }
			if (c == 'q'){ quiet = true; }
			std::cout << c << std::endl;
		}
		else {
    			// First non-vmtrace argument is the target program.
    			args[0] = argv[i]; // argv[0] passed to exec is conventionally the program name
    			++i;

    			int j = 1;
    			while (i < argc && j < MAX_ARGS - 1) {
        			args[j++] = argv[i++];
    			}
    			args[j] = nullptr; // execvp requires a null-terminated argument array
    			break;
		}
	}
	switch (m){
		case m_fifo:
			std::printf("fifo mode");
			FIFO();
			break;
		case m_lru: 
			std::printf("lru mode");
			break;		
		case m_clock: 
			std::printf("clock mode");
			break;
		case m_lfu: 
			std::printf("lfu mode");
			break;
		default: 
			return 1;


	}
				
	return 0;
}

void FIFO(){}
void LRU(){}
void CLOCK(){}
void LFU(){}
