#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

// 각 신호의 지속 시간 (200ms)
#define SIGNAL_TIME 200

// 리듬 패턴 2개, 각 신호의 시작 시점 사이 간격 (ms)
static const int rhythm_patterns[2][3] = {
    {500, 1000, 500},
    {1000, 500, 500}
};

// 밀리초 단위 대기 함수
static void delay_ms(int ms)
{
    usleep(ms * 1000);
}

// 매트릭스 드라이버에 화면 출력 명령 전달
// '0': 전체 소등
// '1': 중앙 사각형 (시각적 리듬 신호)
// '2': 사용자 입력 시작 표시
// '3': 성공 표시 (O)
// '4': 실패 표시 (X)
static void matrix_display(int fd, char command)
{
    if (write(fd, &command, 1) != 1) {
        perror("matrix write");
        close(fd);
        exit(EXIT_FAILURE);
    }
}

// 선택한 리듬 패턴 재생 및 화면 출력 테스트
static void play_rhythm(int fd, int pattern)
{
    int i;

    printf("\nPattern %d\n", pattern + 1);

    matrix_display(fd, '0');

    delay_ms(1000);

    // 하나의 리듬 패턴은 총 4개의 신호로 구성
    for (i = 0; i < 4; i++) {
        if (i % 2 == 0) {
            // 1, 3번째 신호: 중앙 사각형 200ms 점등
            printf("Signal %d: Visual\n", i + 1);

            matrix_display(fd, '1');

            delay_ms(SIGNAL_TIME);

            matrix_display(fd, '0');
        }
        else {
            // 2, 4번째 신호: 버저 동작을 가정한 시뮬레이션
            // 매트릭스 단독 테스트이므로 실제 소리는 출력하지 않음
            printf("Signal %d: Buzzer (simulation)\n",
                i + 1);

            matrix_display(fd, '0');

            delay_ms(SIGNAL_TIME);
        }

        // 신호 지속 시간을 제외한 나머지 시간만 대기
        // 신호 시작 시점 사이의 간격을 리듬 패턴과 일치시킴
        if (i < 3) {
            delay_ms(
                rhythm_patterns[pattern][i]
                - SIGNAL_TIME
            );
        }
    }

    // 리듬 재생 종료 후 사용자 입력 시작 표시
    printf("Input Start\n");

    matrix_display(fd, '2');

    // 실제 버튼 입력 대신 3초간 대기
    delay_ms(3000);

    // 단독 테스트이므로 실제 채점 없이 결과를 임의로 설정
    // 패턴 1은 성공, 패턴 2는 실패 화면 출력
    if (pattern == 0) {
        printf("Success (simulation)\n");
        matrix_display(fd, '3');
    }
    else {
        printf("Fail (simulation)\n");
        matrix_display(fd, '4');
    }

    // 결과 화면을 2초간 유지한 후 전체 소등
    delay_ms(2000);

    matrix_display(fd, '0');
}

int main(void)
{
    int fd;
    int pattern;

    // 매트릭스 디바이스 파일을 쓰기 전용으로 열기
    fd = open("/dev/matrix", O_WRONLY);

    if (fd < 0) {
        perror("open /dev/matrix");
        return 1;
    }

    printf("Matrix Rhythm Test Start\n");

    // 두 가지 리듬 패턴을 순차적으로 테스트
    for (pattern = 0; pattern < 2; pattern++) {
        play_rhythm(fd, pattern);

        delay_ms(1000);
    }

    // 테스트 종료 후 전체 소등 및 디바이스 파일 닫기
    matrix_display(fd, '0');

    close(fd);

    printf("\nMatrix Rhythm Test Complete\n");

    return 0;
}