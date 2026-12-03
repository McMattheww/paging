#include <iostream>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/errno.h>
#include <linux/ptrace.h>
#include <sys/user.h>
#include <deque>
#include "vmtrace.h"
#include <algorithm>
#include <utility>
#include <vector>

void vmclock(char *args[], bool quiet, bool verbose, unsigned int max_alloc){

        pid_t ch_pid = fork();
        if (ch_pid == 0) {
                // Tell parent to trace this process
                ptrace(static_cast<__ptrace_request>(PTRACE_TRACEME), getpid(), nullptr, nullptr);
                raise(SIGSTOP); // stop myself so the parent can start tracing
                execvp(args[0], args);
        } else {
                user_regs_struct regs{};
                unsigned long long address;
                unsigned long page_no, old_page;
                unsigned long memref = 1;
                unsigned int pgfault = 0;
                long page_size = sysconf(_SC_PAGE_SIZE);
                std::vector<std::pair<unsigned long, unsigned int>> memory(max_alloc);
		unsigned int clock = 0;
                wait(nullptr); //wait for child to stop
                ptrace((__ptrace_request) PTRACE_SETOPTIONS, ch_pid, nullptr, PTRACE_O_TRACEEXEC);
                ptrace((__ptrace_request) PTRACE_SYSCALL, ch_pid, nullptr, nullptr);
                wait(nullptr);
                ptrace((__ptrace_request) PTRACE_SINGLESTEP, ch_pid, nullptr, nullptr);
                while(true) {
                        pid_t who = wait(nullptr);
                        if (who == -1 || errno) break;
                        ptrace((__ptrace_request) PTRACE_GETREGS, ch_pid, nullptr, &regs);
                        address = regs.rip;
                        page_no = address / page_size;
                        auto it = memory.begin();
			if (it == memory.end())break;
			while (it->first != page_no){ it++; }
                        if (it == memory.end()){
                                pgfault++;
                                std::printf("Page Fault #%i at %#llx\n", pgfault, address);
				clock++;
				if (clock >= max_alloc){clock = 0;}
                                if (memory.size() > max_alloc){
					auto it = std::next(memory.begin(), clock);
					while (it->second == 1){
						it->second = 0;
						it++;
						if (it == memory.end()){
							it = memory.begin();
						}
					}
                                        memory.erase(it);
					memory.emplace_back(page_no, 1);
                                }
                        }
			else{
				it->second = 1;
			}

                        if (!quiet && (memref == 1 || old_page != page_no))std::printf("[%ld/%i] at %#llx  Page %#lx\n", memref, pgfault, address, page_no);
                        else if (!quiet && verbose) std::printf("[%ld/%i] at %#llx\n", memref, pgfault, address);
                        old_page = page_no;
                        memref++;
			//clock++;
			//if (clock >= max_alloc){clock = 0;}
                        ptrace((__ptrace_request) PTRACE_SINGLESTEP, ch_pid, nullptr, nullptr);
                }
                std::cout << "From Parent" << std::endl;
        }
        return;
}
