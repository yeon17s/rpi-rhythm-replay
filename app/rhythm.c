#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>

#include <sys/ioctl.h>

#define BUZZER_MAGIC 0xBD
#define BUZZER_BEEP _IO(BUZZER_MAGIC, 0)
#define BUZZER_OFF  _IO(BUZZER_MAGIC, 1)

#define print_usage() printf("usage: %s <1-2>\n", argv[0])

#define SIGNAL_MS 200           // 신호 하나의 길이
#define TOLERANCE_MS 200        // 허용한 오차 시간
#define INPUT_TIMEOUT_MS 5000   // 입력 시작 후 버튼 4번을 기다리는 최대 시간

//신호 사이 간격 3개 (buzzertest, matrixtest와 같은 값)
int patterns[2][3] = {
    {500, 1000, 500},
    {1000, 500, 500},
};

int fd_matrix, fd_buzzer, fd_button;

//CLOCK_MONOTONIC 현재 시각 (ns) - 버튼 드라이버의 ktime_get_ns()와 같은 시계
long long now_ns(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

//지정한 시각(ns)까지 대기 - 시작 시각 기준이라 오차가 쌓이지 않음
void sleep_until(long long t)
{
    struct timespec ts;

    ts.tv_sec = t / 1000000000LL;
    ts.tv_nsec = t % 1000000000LL;
    clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL);
}

//매트릭스에 문자 한 바이트 전송 ('0' 끄기, '1' 사각형, '2' 입력 시작, '3' O, '4' X)
void matrix_show(char c)
{
    if(write(fd_matrix, &c, 1) != 1)
        perror("error: write /dev/matrix");
}

//버저를 ms 동안 울림 (드라이버 hrtimer가 알아서 끔)
void buzzer_beep(unsigned int ms)
{
    if(ioctl(fd_buzzer, BUZZER_BEEP, (unsigned long)ms) < 0)
        perror("error: ioctl /dev/buzzer");
}

//쌓여 있던 버튼 기록 버리기 (재생 중에 누른 것 제외)
void button_flush(void)
{
    char line[32];

    while(read(fd_button, line, sizeof(line)) > 0)
        ;
}

//버튼 한 번 누른 시각(ns)을 받음, 시간 초과면 -1
int button_wait(long long *ts, long long deadline)
{
    char line[32];
    int n;

    while(now_ns() < deadline) {
        n = read(fd_button, line, sizeof(line) - 1);
        if(n > 0) {
            line[n] = '\0';
            *ts = strtoll(line, NULL, 10);
            return 0;
        }
        if(n < 0 && errno != EAGAIN) {
            perror("error: read /dev/button");
            return -1;
        }
        usleep(5000);   // 5ms 쉬고 다시 확인 (시각은 드라이버가 재므로 정확도와 무관)
    }
    return -1;
}

int main(int argc, char **argv)
{
    int i, n;
    int ok = 1;
    int got = 0;
    long long base, start, deadline;
    long long onset[4];
    long long press[4];
    long long gap_ms, err_ms;

    if(argc < 2) {
        print_usage();
        return 1;
    }
    n = atoi(argv[1]);
    if(n < 1 || n > 2) {
        print_usage();
        return 1;
    }

    fd_matrix = open("/dev/matrix", O_WRONLY);
    if(fd_matrix < 0) {
        printf("error: open /dev/matrix\n");
        return 1;
    }
    fd_buzzer = open("/dev/buzzer", O_RDWR);
    if(fd_buzzer < 0) {
        printf("error: open /dev/buzzer\n");
        close(fd_matrix);
        return 1;
    }
    fd_button = open("/dev/button", O_RDONLY | O_NONBLOCK);
    if(fd_button < 0) {
        printf("error: open /dev/button\n");
        close(fd_buzzer);
        close(fd_matrix);
        return 1;
    }

    //화면 끄고 1초 대기
    matrix_show('0');
    usleep(1000 * 1000);

    //신호 4개 재생 (1, 3번째 매트릭스 / 2, 4번째 버저)
    onset[0] = 0;
    for(i = 0; i < 3; i++)
        onset[i + 1] = onset[i] + patterns[n - 1][i];

    printf("pattern %d: %d / %d / %d ms\n", n,
        patterns[n - 1][0], patterns[n - 1][1], patterns[n - 1][2]);

    base = now_ns();
    for(i = 0; i < 4; i++) {
        sleep_until(base + onset[i] * 1000000LL);
        if(i % 2 == 0) {
            matrix_show('1');
            sleep_until(base + (onset[i] + SIGNAL_MS) * 1000000LL);
            matrix_show('0');
        } else {
            buzzer_beep(SIGNAL_MS);
        }
    }
    sleep_until(base + (onset[3] + SIGNAL_MS) * 1000000LL);

    //입력 시작: 재생 중 누른 것은 버리고 시작 시각 기록
    button_flush();
    matrix_show('2');
    start = now_ns();
    deadline = start + INPUT_TIMEOUT_MS * 1000000LL;
    printf("input start\n");

    //버튼 4번 받기 (시작 시각 이전 기록은 건너뜀)
    while(got < 4) {
        if(button_wait(&press[got], deadline) < 0)
            break;
        if(press[got] < start)
            continue;
        got++;
    }

    //세 간격을 기준과 비교
    if(got < 4) {
        printf("timeout: %d presses\n", got);
        ok = 0;
    } else {
        for(i = 0; i < 3; i++) {
            gap_ms = (press[i + 1] - press[i]) / 1000000LL;
            err_ms = gap_ms - patterns[n - 1][i];
            printf("gap %d: %lld ms (target %d, error %+lld)\n",
                i + 1, gap_ms, patterns[n - 1][i], err_ms);
            if(err_ms > TOLERANCE_MS || err_ms < -TOLERANCE_MS)
                ok = 0;
        }
    }

    //결과 표시 2초 후 끄기
    if(ok) {
        printf("result: O\n");
        matrix_show('3');
    } else {
        printf("result: X\n");
        matrix_show('4');
    }
    usleep(2000 * 1000);
    matrix_show('0');

    ioctl(fd_buzzer, BUZZER_OFF, NULL);
    close(fd_button);
    close(fd_buzzer);
    close(fd_matrix);

    return 0;
}
