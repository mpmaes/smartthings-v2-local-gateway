#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <termios.h>
#include <poll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

static volatile sig_atomic_t running = 1;
static void stop(int sig) { (void)sig; running = 0; }
static int write_all(int fd, const unsigned char *p, size_t n) {
    while (n) {
        ssize_t k = write(fd, p, n);
        if (k > 0) { p += k; n -= (size_t)k; continue; }
        if (k < 0 && errno == EINTR) continue;
        if (k < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            struct pollfd f = {fd, POLLOUT, 0};
            if (poll(&f, 1, 3000) > 0) continue;
        }
        return -1;
    }
    return 0;
}
static speed_t speed_for(long baud) {
    switch (baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
        default: return 0;
    }
}
int main(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s DEVICE TCP_PORT BAUD FLOW(rtscts|none)\n", argv[0]);
        return 2;
    }
    char *end;
    long port = strtol(argv[2], &end, 10);
    if (*end || port < 1024 || port > 65535) { fprintf(stderr, "Invalid port\n"); return 2; }
    long baud = strtol(argv[3], &end, 10);
    speed_t speed = speed_for(baud);
    if (*end || !speed) { fprintf(stderr, "Unsupported baud rate\n"); return 2; }
    int flow = strcmp(argv[4], "rtscts") == 0;
    if (!flow && strcmp(argv[4], "none") != 0) { fprintf(stderr, "Invalid flow setting\n"); return 2; }
    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    signal(SIGPIPE, SIG_IGN);
    int serial = open(argv[1], O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (serial < 0) { perror("open serial"); return 1; }
    struct termios t, original;
    if (tcgetattr(serial, &t) < 0) { perror("tcgetattr"); close(serial); return 1; }
    original = t;
    cfmakeraw(&t);
    t.c_cflag |= CLOCAL | CREAD | CS8;
    t.c_cflag &= ~(PARENB | CSTOPB | CSIZE);
    t.c_cflag |= CS8;
#ifdef CRTSCTS
    if (flow) t.c_cflag |= CRTSCTS;
    else t.c_cflag &= ~CRTSCTS;
#else
    if (flow) { fprintf(stderr, "RTS/CTS not supported\n"); close(serial); return 1; }
#endif
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    if (cfsetispeed(&t, speed) || cfsetospeed(&t, speed) || tcsetattr(serial, TCSANOW, &t)) {
        perror("serial config"); close(serial); return 1;
    }
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) { perror("socket"); tcsetattr(serial,TCSANOW,&original); close(serial); return 1; }
    int one = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);
    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) || listen(server, 1)) {
        perror("listen"); close(server); tcsetattr(serial,TCSANOW,&original); close(serial); return 1;
    }
    fprintf(stderr, "Listening on TCP %ld -> %s (%ld, %s)\n", port, argv[1], baud, argv[4]);
    fflush(stderr);
    while (running) {
        struct pollfd acceptfd = {server, POLLIN, 0};
        if (poll(&acceptfd, 1, 500) <= 0) continue;
        int client = accept(server, NULL, NULL);
        if (client < 0) continue;
        setsockopt(client, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
        fprintf(stderr, "Client connected\n");
        unsigned char buf[4096];
        while (running) {
            struct pollfd fds[2] = {{client, POLLIN, 0}, {serial, POLLIN, 0}};
            int n = poll(fds, 2, 500);
            if (n < 0) { if (errno == EINTR) continue; break; }
            if (n == 0) continue;
            if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) break;
            if (fds[0].revents & POLLIN) {
                ssize_t k = read(client, buf, sizeof(buf));
                if (k <= 0 || write_all(serial, buf, (size_t)k)) break;
            }
            if (fds[1].revents & (POLLERR | POLLNVAL)) break;
            if (fds[1].revents & POLLIN) {
                ssize_t k = read(serial, buf, sizeof(buf));
                if (k < 0 && errno != EAGAIN && errno != EINTR) break;
                if (k > 0 && write_all(client, buf, (size_t)k)) break;
            }
        }
        close(client);
        fprintf(stderr, "Client disconnected\n");
    }
    close(server);
    tcsetattr(serial, TCSANOW, &original);
    close(serial);
    return 0;
}
