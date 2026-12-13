#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define DEVICE_PATH "/dev/button"
#define PRESS_COUNT 4

static int read_timestamp(int fd, uint64_t *timestamp)
{
    char buf[32];
    char *end;
    ssize_t n;
    uintmax_t value;

    do {
        n = read(fd, buf, sizeof(buf) - 1);
    } while (n < 0 && errno == EINTR);

    if (n < 0) {
        perror("read " DEVICE_PATH);
        return -1;
    }

    if (n == 0) {
        fputs("장치에서 데이터를 받지 못했습니다.\n", stderr);
        return -1;
    }

    buf[n] = '\0';
    errno = 0;
    value = strtoumax(buf, &end, 10);

    if (errno || buf[0] < '0' || buf[0] > '9' ||
        end != buf + n - 1 || *end != '\n' || value > UINT64_MAX) {
        fputs("잘못된 타임스탬프 형식입니다. 새 button.ko를 확인하세요.\n",
              stderr);
        return -1;
    }

    *timestamp = (uint64_t)value;
    return 0;
}

int main(void)
{
    const double target_ms[PRESS_COUNT - 1] = {500.0, 1000.0, 500.0};
    const double tolerance_ms = 200.0;
    uint64_t timestamps[PRESS_COUNT];
    uint64_t start_ns;
    struct timespec start;
    int passed = 1;
    int fd;

    fd = open(DEVICE_PATH, O_RDONLY);
    if (fd < 0) {
        perror("open " DEVICE_PATH);
        return EXIT_FAILURE;
    }

    if (clock_gettime(CLOCK_MONOTONIC, &start) < 0) {
        perror("clock_gettime");
        close(fd);
        return EXIT_FAILURE;
    }

    start_ns = (uint64_t)start.tv_sec * UINT64_C(1000000000)
             + (uint64_t)start.tv_nsec;

    puts("버튼을 4번 누르세요: 첫 입력 → 0.5초 → 1초 → 0.5초");
    fflush(stdout);

    for (int i = 0; i < PRESS_COUNT; ) {
        uint64_t timestamp;

        if (read_timestamp(fd, &timestamp) < 0) {
            close(fd);
            return EXIT_FAILURE;
        }

        if (timestamp < start_ns)
            continue;

        timestamps[i++] = timestamp;
        printf("%d번째 입력 감지\n", i);
        fflush(stdout);
    }

    close(fd);

    for (int i = 0; i < PRESS_COUNT - 1; i++) {
        double interval_ms = (timestamps[i + 1] - timestamps[i]) / 1e6;
        double error_ms = interval_ms - target_ms[i];

        printf("구간 %d: %.1f ms (목표 %.0f ms, 오차 %+.1f ms)\n",
               i + 1, interval_ms, target_ms[i], error_ms);

        if (error_ms < -tolerance_ms || error_ms > tolerance_ms)
            passed = 0;
    }

    puts(passed ? "결과: 성공" : "결과: 실패");
    return EXIT_SUCCESS;
}

