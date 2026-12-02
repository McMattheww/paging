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


int main(int argc, char* argv[]) {
	//parse command line args
	if (argc == 1) { 
		std::printf("Usage: \nvmtrace <vmtrace args> <program to simulate> <program args>\n");
		return 1; //need at least one arg to designate program to simulate, exiting
	}

	bool quiet = false;
	bool verbose = false;
	char *program;
	char *args[MAX_ARGS];
	mode m = m_fifo;
	unsigned int max_alloc;

	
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

    			std::printf("Program: %s\n", args[0]);
			std::printf("Arg1: %s\n", args[1]);
    			break;
		}
		
			
	}
	return 0;
}

/*
int main(int argc, char* argv[]) {
	//todo parse args

	pid_t ch_pid = fork();
	if (ch_pid == 0) {
		// Tell parent to trace this process
		ptrace(static_cast<__ptrace_request>(PTRACE_TRACEME), getpid(), nullptr, nullptr);
        	raise(SIGSTOP); // stop myself so the parent can start tracing
        	char *args[] = {(char *) "./short-loop", nullptr};
        	execvp(args[0], args);
	} else {
        	user_regs_struct regs{};
		unsigned long long address;
		unsigned long page_no;
		unsigned long memref = 1;
		long page_size = sysconf(_SC_PAGESIZE);
		perror("after sysconf");
        	wait(nullptr); //wait for child to stop
        	perror("After first wait in parent");
		ptrace((__ptrace_request) PTRACE_SETOPTIONS, ch_pid, nullptr, PTRACE_O_TRACEEXEC);
        	perror("After PTRACE_SETOPTIONS");     
        	ptrace((__ptrace_request) PTRACE_SYSCALL, ch_pid, nullptr, nullptr);
        	perror("After first sys call (exec)");
		wait(nullptr);
		ptrace((__ptrace_request) PTRACE_SINGLESTEP, ch_pid, nullptr, nullptr);
        	while(true) {
            		pid_t who = wait(nullptr);
                	if (errno) perror("After parent wait in loop");
            		if (who == -1 || errno) break;
            		// Get information about the current system call
            		ptrace((__ptrace_request) PTRACE_GETREGS, ch_pid, nullptr, &regs);
            		if (errno) perror("After GET_STEP_INFO");
	    		address = regs.rip;
			page_no = address / page_size;
			std::printf("[%ld/pgfault] At: %#llx  Page:%ld\n", memref, address, page_no);	
			memref++;
            		// Continue tracing to the next system call of the child process
            		ptrace((__ptrace_request) PTRACE_SINGLESTEP, ch_pid, nullptr, nullptr);
		}
        	std::cout << "From Parent" << std::endl;
        }
	return 0;
}
*/



void FIFO(){}
void LRU(){}
void CLOCK(){}
void LFU(){}
