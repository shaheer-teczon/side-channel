// Security-Hardened Infrastructure Tenancy Endpoint
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>

#define PASSWORD_LEN 14

extern char** __environ;

char password[16] = {0, };

static void reap_zombies(int signo) {
    (void)signo;
    while (waitpid(-1, NULL, WNOHANG) > 0) {}
}

// Constant time compare
static unsigned char compare_passwords(const char* p1, const char* p2) {
    unsigned long ret = 0;
    asm volatile (
        ".rept 2\n"
        "mov (%%rdi, %%rcx, 8), %%r8\n"
        "xor (%%rsi, %%rcx, 8), %%r8\n"
        "or %%r8, %%rax\n"
        "inc %%rcx\n"
        ".endr\n"
        : "+a"(ret)
        : "D"(p1), "S"(p2), "c"(0)
        : "r8"
    );
    return ret == 0 ? 1 : 0;
}

static void send_buffer(int fd, const unsigned char* buf, unsigned long len) {
    unsigned long bytes_sent = 0;

    do {
        ssize_t status = write(fd, buf + bytes_sent, len - bytes_sent);
        if (status <= 0) {
            perror("write");
            exit(EXIT_FAILURE);
        }
        bytes_sent += status;
    } while (bytes_sent < len);
}

static unsigned long recvline(int fd, char* buf, unsigned long maxlen) {
    unsigned long bytes_received = 0;

    while (bytes_received < maxlen) {
        ssize_t status = read(fd, buf + bytes_received,1);
        if (status <= 0) {
            perror("read");
            exit(EXIT_FAILURE);
        }

        if (buf[bytes_received] == '\n') {
            buf[bytes_received] = '\0';
            break;
        }

        bytes_received += status;
    }

    return bytes_received;
}

static void handle_connection(int client_fd) {
    const char passwd_prompt[] = "Enter the password: ";
    char user_input[16] = {0, };
    char flagbuf[64] = {0, };
    size_t bytes_read;
    FILE* f;

    send_buffer(client_fd, (void*) passwd_prompt, strlen(passwd_prompt));
    recvline(client_fd, user_input, sizeof(user_input));

    if (!compare_passwords(user_input, password)) {
        // The passwords don't match
        send_buffer(client_fd, (void*) "Wrong password!\n", strlen("Wrong password!\n"));
        return;
    }

    // The passwords match - congrats, you now get access to the flag

    f = fopen("./flag.txt", "r");
    if (!f)
        return;

    bytes_read = fread(flagbuf, 1, sizeof(flagbuf) - 1, f);
    flagbuf[bytes_read] = '\0';
    send_buffer(client_fd, (void*) flagbuf, strlen(flagbuf));
    fclose(f);
}

static void init_password(void) {
    FILE* f = fopen("/dev/urandom", "r");
    size_t bytes_read = 0;

    if (!f) {
        perror("fopen /dev/urandom");
        exit(EXIT_FAILURE);
    }

    do {
        bytes_read += fread(password, 1, PASSWORD_LEN - bytes_read, f);
    } while (bytes_read < PASSWORD_LEN);

    fclose(f);

    for (unsigned int i = 0; i < PASSWORD_LEN; i++)
        password[i] = (char) ((unsigned char)'a' + ((unsigned char)password[i] % ('z' - 'a')));
}

int main(int argc, char* argv[]) {
    int server_fd, client_fd, opt;
    unsigned long port = 4444;
    struct sockaddr_in addr;
    socklen_t addrlen = sizeof(addr);

    if (argc > 1) {
        char* endptr = NULL;

        if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
            printf("Usage: %s [<port>]\n", argv[0]);
            exit(EXIT_SUCCESS);
        }

        port = strtoul(argv[1], &endptr, 0);
        if (*endptr != '\0') {
            printf("Invalid port '%s'\n", argv[1]);
            exit(EXIT_FAILURE);
        }
    }

    signal(SIGCHLD, reap_zombies);

    init_password();
    printf("Password virtual address 0x%lx\n", (unsigned long) password);
    printf("The password is '%s'\n", password);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    opt = 1;

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        printf("Port %lu seems to be in use already. You can specify a custom port by running '%s <port>'\n", port, argv[0]);
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 16) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %lu...\n", port);

    fflush(stdout);

    while (1) {
        pid_t pid;

        client_fd = accept(server_fd, (struct sockaddr *)&addr, &addrlen);
        if (client_fd < 0) {
            usleep(1000);
            continue;
        }

        pid = fork();

        if (pid == 0) {
            // Child
            close(server_fd);
            handle_connection(client_fd);
            close(client_fd);
            exit(0);
        }

        // Parent
        close(client_fd);
        if (pid < 0)
            exit(EXIT_FAILURE);
        usleep(1000);
    }

    return 0;
}
