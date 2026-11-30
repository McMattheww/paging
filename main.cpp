#include <iostream>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/errno.h>
#include <linux/ptrace.h>
#include <sys/user.h>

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
		long page_size = sysconf(PAGE_SIZE);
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
