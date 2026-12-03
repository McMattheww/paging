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
                unsigned long long address; //current address
                unsigned long page_no, old_page; //current page no
                unsigned long memref = 1; //mem reference count
                unsigned int pgfault = 0; //page fault count
                long page_size = sysconf(_SC_PAGE_SIZE);
		std::vector<std::pair<unsigned long, unsigned int>> memory;
		memory.reserve(max_alloc);
		unsigned int clock = 0; //track current clock index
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
			auto it = std::find_if(memory.begin(), memory.end(),[page_no](const auto& frame) {
				return frame.first == page_no;
    			});

			if (it == memory.end()) {
    				++pgfault;
    				std::printf("Page Fault #%u at %#llx\n", pgfault, address);

    				if (memory.size() < max_alloc) {
        				// there is an unused frame
        				memory.emplace_back(page_no, 1);
    				} 
				else {
        				// frames are full. give referenced pages a second chance
        				while (memory[clock].second == 1) {
            					memory[clock].second = 0;
            					clock = (clock + 1) % max_alloc;
        				}

        			// replace the unreferenced page at the clock hand
        			memory[clock] = {page_no, 1};
        			clock = (clock + 1) % max_alloc;
    				}
			} 
			else {
    				// page hit: mark it referenced.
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
                memref--;
                double percent = memref == 0 ? 0.0 : 100.0 * pgfault / memref;
                std::printf("Page Allocation: %i, RefCount: %ld, Page Faults: %i (%.3f%%)\n", max_alloc, memref, pgfault, percent);
        }
        return;
}
