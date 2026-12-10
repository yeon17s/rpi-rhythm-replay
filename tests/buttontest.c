#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/ioctl.h>

#define SSEG_MAGIC 0xBC
#define SSEG_SET_ALL _IO(SSEG_MAGIC, 0)
#define SSEG_SET_CLEAR _IO(SSEG_MAGIC, 1)

int main(int argc, char **argv)
{
    int num = 0;
    int fd_btn, fd_sseg;
    uint8_t bval;
    uint8_t dummy_read; // 드라이버로부터 데이터를 받기 위한 버퍼
    
    // 1. 장치 파일 열기
    fd_btn = open("/dev/button", O_RDONLY);
    if (fd_btn < 0) {
        perror("dev open error: /dev/button");
        return -1;
    }

    fd_sseg = open("/dev/7segment", O_WRONLY);
    if (fd_sseg < 0) {
        perror("dev open error: /dev/7segment");
        close(fd_btn);
        return -1;
    }

    printf("=== Button + 7-Segment Test Started ===\n");
    printf("Press the button to change numbers (0-9).\n");
    printf("Pressing button when num is 9 will clear the display.\n");

    num = 0; // 초기값 설정 (기존 오타 num - 0 수정)
    
    while (1) {
        // [핵심] 드라이버의 down_interruptible이 인터럽트 발생 전까지 여기서 대기합니다.
        // 읽을 크기를 1로 지정하여 드라이버가 동작하도록 합니다.
        if (read(fd_btn, &dummy_read, 1) < 0) {
            perror("read error");
            break;
        }

        // 버튼이 눌려 read가 리턴되면 아래 로직이 실행됩니다.
        if (num < 0) {
            printf("Button pressed: Clearing 7-segment\n");
            ioctl(fd_sseg, SSEG_SET_CLEAR, NULL);
        } else {
            printf("Button pressed: Writing number %d\n", num);
            bval = (uint8_t)num;
            write(fd_sseg, &bval, sizeof(bval));
        }

        // 숫자 업데이트 로직
        num++;
        if (num > 9) {
            num = -1; // 다음 버튼 클릭 시 CLEAR 실행을 위해 -1로 설정
        }
    }

    close(fd_btn);
    close(fd_sseg);

    return 0;
}

