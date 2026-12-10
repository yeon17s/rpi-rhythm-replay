#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>

#include <sys/ioctl.h>

#define BUZZER_MAGIC 0xBD
#define BUZZER_BEEP _IO(BUZZER_MAGIC, 0)
#define BUZZER_OFF  _IO(BUZZER_MAGIC, 1)

#define print_usage() printf("usage: %s (on | off | beep <ms> | pattern <1-2>)\n", argv[0])

#define BEEP_MS 100

//신호 사이 간격 3개
int patterns[2][3] = {
    {500, 1000, 500},
    {1000, 500, 500},
};

int main(int argc, char **argv)
{
    int ret;
    int fd;
    int i, n, ms;
    uint8_t bval;

     if(argc < 2) {
        return 1;
    }
    fd = open("/dev/buzzer", O_RDWR);

    if(fd < 0){
        printf("error: open /dev/buzzer\n");
        return 1;
    }

    if(strcmp(argv[1], "on") == 0) {
        bval = 1;
        ret = write(fd, &bval, sizeof(bval));
        if(ret < 0) {
            printf("error: write to /dev/buzzer\n");
        }
        printf("press Enter to stop\n");
        getchar();      // 앱이 끝나면 드라이버가 끔 Enter 까지 기다림
    } else if(strcmp(argv[1], "off") == 0) {
        ioctl(fd, BUZZER_OFF, NULL);
    
    } else if(strcmp(argv[1], "beep") == 0 && argc == 3) {
        ms = atoi(argv[2]);
        ret = ioctl(fd, BUZZER_BEEP, ms);
        if(ret < 0) {
            printf("error: beep time must be 1~5000 ms\n");
        }
        usleep((ms + 50) * 1000);   //소리가 끝날 때까지 기다림
    } else if(strcmp(argv[1], "pattern") == 0 && argc == 3) {
        n = atoi(argv[2]);
        if(n < 1 || n > 2) {
            print_usage();
            close(fd);
            return 1;
        }
        printf("pattern %d: %d / %d / %d ms\n", n,
               patterns[n-1][0], patterns[n-1][1], patterns[n-1][2]);

        for(i = 0; i < 4; i++) {
            ioctl(fd, BUZZER_BEEP, BEEP_MS);  //100 ms 울림 커널 타이머로끈다
            printf("signal %d\n", i + 1);
            if(i < 3) {
                usleep(patterns[n-1][i] * 1000);  //다음 신호까지 대기
            }
        }
        usleep((BEEP_MS + 50) * 1000);
    } else {
        print_usage();
    }

    close(fd);
    return 0;
}
