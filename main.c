#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#include <stdlib.h>

void read_process_info(const char *pid_str) {
    char path[256];
    char buffer[1024];
    int fd;
    ssize_t bytes_read;
    
    // Read process name from /proc/PID/comm
    snprintf(path, sizeof(path), "/proc/%s/comm", pid_str);
    fd = open(path, O_RDONLY);
    if (fd != -1) {
        bytes_read = read(fd, buffer, sizeof(buffer) - 1);
        if (bytes_read > 0) {
            buffer[bytes_read - 1] = '\0'; // Remove newline
            printf("PID: %s, Name: %s", pid_str, buffer);
        }
        close(fd);
    }
    
    // Read command line from /proc/PID/cmdline
    snprintf(path, sizeof(path), "/proc/%s/cmdline", pid_str);
    fd = open(path, O_RDONLY);
    if (fd != -1) {
        bytes_read = read(fd, buffer, sizeof(buffer) - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            // cmdline uses null separators, replace with spaces
            for (int i = 0; i < bytes_read - 1; i++) {
                if (buffer[i] == '\0') buffer[i] = ' ';
            }
            printf(", Command: %s", buffer);
        }
        close(fd);
    }
    printf("\n");
}

int is_number(const char *str) {
    while (*str) {
        if (*str < '0' || *str > '9') return 0;
        str++;
    }
    return 1;
}

void list_processes() {
    DIR *proc_dir;
    struct dirent *entry;
    
    // Open /proc directory
    proc_dir = opendir("/proc");
    if (proc_dir == NULL) {
        perror("opendir /proc failed");
        return;
    }
    
    printf("Current processes:\n");
    printf("==================\n");
    
    // Read directory entries
    while ((entry = readdir(proc_dir)) != NULL) {
        // Only process numeric directory names (PIDs)
        if (is_number(entry->d_name)) {
            read_process_info(entry->d_name);
        }
    }
    
    closedir(proc_dir);
}

int main() {
    printf("Demonstrating 'everything is a file' with /proc filesystem\n\n");
    
    // Show current process info
    pid_t my_pid = getpid();
    printf("My PID: %d\n", my_pid);
    
    // Read my own process info
    char my_pid_str[20];
    snprintf(my_pid_str, sizeof(my_pid_str), "%d", my_pid);
    printf("Reading my own process info:\n");
    read_process_info(my_pid_str);
    
    printf("\n");
    
    // List first 10 processes (to avoid spam)
    DIR *proc_dir = opendir("/proc");
    struct dirent *entry;
    int count = 0;
    
    printf("First 10 processes:\n");
    printf("==================\n");
    
    if (proc_dir) {
        while ((entry = readdir(proc_dir)) != NULL && count < 10) {
            if (is_number(entry->d_name)) {
                read_process_info(entry->d_name);
                count++;
            }
        }
        closedir(proc_dir);
    }
    
    // Show how to "refresh" - just read again!
    printf("\nTo 'refresh', just read the files again...\n");
    sleep(1);
    printf("My PID after 1 second (same process):\n");
    read_process_info(my_pid_str);
    
    return 0;
}