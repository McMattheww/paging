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
#include <unordered_map>
#include <climits>

void vmlfu(char *args[], bool quiet, bool verbose, unsigned int max_alloc){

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
                unsigned long memref = 1; //memory reference count
                unsigned int pgfault = 0; //page fault count
                long page_size = sysconf(_SC_PAGE_SIZE);
                std::unordered_map<unsigned long, unsigned long> memory;
                wait(nullptr); //wait for child to stop
                ptrace((__ptrace_request) PTRACE_SETOPTIONS, ch_pid, nullptr, PTRACE_O_TRACEEXEC);
                ptrace((__ptrace_request) PTRACE_SYSCALL, ch_pid, nullptr, nullptr);
                wait(nullptr);
                ptrace((__ptrace_request) PTRACE_SINGLESTEP, ch_pid, nullptr, nullptr); //start stepping
                while(true) {
                        pid_t who = wait(nullptr);
                        if (who == -1 || errno) break;
                        ptrace((__ptrace_request) PTRACE_GETREGS, ch_pid, nullptr, &regs);
                        address = regs.rip;
                        page_no = address / page_size;
                        auto it = memory.find(page_no);
                        if (it == memory.end()){ //if address was not in memory
                                pgfault++;
                                std::printf("Page Fault #%i at %#llx\n", pgfault, address);
                                memory[page_no] = 1;//set initial reference count to 1
                                if (memory.size() > max_alloc){ //if no space left
                                        unsigned long least_used_page;
                                        unsigned long least_usage_count = ULONG_MAX;

                                        for (const auto& entry : memory) { //find current page in memory with lowest reference count, remove
                                                if (entry.second < least_usage_count) {
                                                        least_usage_count = entry.second;
                                                        least_used_page = entry.first;
                                                }
                                        }

                                        memory.erase(least_used_page);

                                }
                        }
                        else{ //page was already in memory
                                memory[page_no] = memory[page_no] + 1; //increase reference count
                        }

                        if (!quiet && (memref == 1 || old_page != page_no))std::printf("[%ld/%i] at %#llx  Page %#lx\n", memref, pgfault, address, page_no);
                        else if (!quiet && verbose) std::printf("[%ld/%i] at %#llx\n", memref, pgfault, address);
                        old_page = page_no;
                        memref++;
                        ptrace((__ptrace_request) PTRACE_SINGLESTEP, ch_pid, nullptr, nullptr);
                }
                memref--;
                double percent = memref == 0 ? 0.0 : 100.0 * pgfault / memref;
                std::printf("Page Allocation: %i, RefCount: %ld, Page Faults: %i (%.3f%%)\n", max_alloc, memref, pgfault, percent);
        }
        return;
}
