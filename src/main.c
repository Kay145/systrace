#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/user.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command> [args...]\n", argv[0]);
        return EXIT_FAILURE;
    }

    pid_t child_pid = fork();

    if (child_pid < 0) {
        perror("Fork failed");
        return EXIT_FAILURE;
    }

    if (child_pid == 0) {
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        raise(SIGSTOP);
        execvp(argv[1], &argv[1]);
        perror("Exec failure");
        exit(EXIT_FAILURE);
    } else {
        int status;
        waitpid(child_pid, &status, 0);

        ptrace(PTRACE_SETOPTIONS, child_pid, NULL, PTRACE_O_TRACESYSGOOD);

        struct user_regs_struct registers;
        // Tracking variable to only print parameters on system call ENTRY
        int is_entry = 1; 

        while (1) {
            if (ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL) < 0) {
                break;
            }

            waitpid(child_pid, &status, 0);

            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                printf("\n[Tracer] Target execution finished.\n");
                break;
            }

            if (WIFSTOPPED(status) && WSTOPSIG(status) == (SIGTRAP | 0x80)) {
                if (ptrace(PTRACE_GETREGS, child_pid, NULL, &registers) >= 0) {
                    
                    // Only log details when entering the system call
                    if (is_entry) {
                        long syscall_number = registers.orig_rax;
                        
                        // Extract raw values from the parameter hardware registers
                        unsigned long arg1 = registers.rdi;
                        unsigned long arg2 = registers.rsi;
                        unsigned long arg3 = registers.rdx;

                        switch (syscall_number) {
                            case 1: // write(fd, buf, count)
                                printf("\nwrite(fd: %lu, buf_addr: 0x%lx, count: %lu)", arg1, arg2, arg3);
                                break;
                            case 3: // close(fd)
                                printf("\nclose(fd: %lu)", arg1);
                                break;
                            case 12: // brk(target_addr)
                                printf("\nbrk(alloc_addr: 0x%lx)", arg1);
                                break;
                            default:
                                printf("\nsyscall_id_%ld(arg1: 0x%lx, arg2: 0x%lx)", syscall_number, arg1, arg2);
                                break;
                        }
                    }
                    
                    // Toggle the entry flag: system calls trap twice (Entry -> Exit -> Entry)
                    is_entry = !is_entry;
                }
            }
        }
    }

    return EXIT_SUCCESS;
}