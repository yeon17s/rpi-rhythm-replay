# 1. 드라이버 역할 및 구현 파일

화면·소리 리듬 복제기에서 두 번째와 네 번째 신호를 소리로 제시한다. 버저 커널 드라이버와 단독 테스트 프로그램을 작성하여 실제 출력 동작을 확인하였다.

| **파일**     | **역할**                                         |
|--------------|--------------------------------------------------|
| buzzer.c     | GPIO 직접 제어, 버저 켜기·끄기 및 지정 시간 울림 |
| Makefile     | 커널 모듈 빌드 설정 (buzzer.ko 생성)             |
| buzzertest.c | 두 가지 리듬 패턴과 소리 출력 단독 검증          |

# 2. 사용 부품 및 GPIO 핀 배치

Raspberry Pi 4B, GPIO EXTENSION BOARD, 액티브 버저(MB12A05), NPN 트랜지스터(S8050), 1 kΩ 저항, 다이오드(1N4148), 브레드보드 및 점퍼선을 사용한다. GPIO 번호는 최종 설계 메모의 BCM 번호를 기준으로 한다.

| **구분**    | **물리 핀** | **연결**                         |
|-------------|-------------|----------------------------------|
| BCM GPIO 13 | 33          | 1 kΩ 저항 → 트랜지스터 베이스(B) |
| 5 V         | 4           | 버저(+), 다이오드 캐소드         |
| GND         | 39          | 트랜지스터 이미터(E)             |

# 3. 하드웨어 구동 원리

액티브 버저는 안에 코일과 철심, 진동판, 발진회로, 음향구멍이 있다. 전원을 연결하면 코일에 전류가 흐르게 된다. 이 때 발진 회로가 전류를 빠르게 켜고 끄는 것을 반복해, 자기장이 진동판을 코일 쪽으로 당기며 전류가 멈추면 판이 제자리로 돌아가는 움직임이 생기는데 이런 움직임이 소리를 만든다. 패시브 버저는 구동회로가 없어서 전류를 빠르게 켰다 껐다하는 신호를 직접 넣어야하지만,  액티브 버저의 경우, 구동회로가 내장되어 직류 전압만 주면 소리가 난다. 따라서 드라이버는 주파수를 만들지 않고 켜고 끄기만 한다.
버저는 5 V 정격이므로 GPIO에 직접 연결하지 않고, GPIO 13이 1 kΩ 저항을 거쳐 NPN 트랜지스터를 켜고 끈다. 

• 신호 길: GPIO 13 → 1kΩ → 트랜지스터 베이스(B) → 이미터(E) → GND
• 소리 길: 5V → 버저 → 트랜지스터(컬렉터 C → 이미터 E) → GND
GPIO 13 이 HIGH 면 신호 길로 작은 전류가 흘러 트랜지스터가 열리고, 소리 길로 전류가 흘러 버저가 울린다. LOW 면
트랜지스터가 닫혀 꺼진다. 

버저 내부 코일은 흐르던 전류가 끊길 때  반대 방향으로 큰 역전압을 만든다. 버저와 병렬로 연결한 다이오드가 이 전류를 돌려보내 트랜지스터를 보호한다.

# 4. GPIO 레지스터 직접 제어

외부 GPIO 라이브러리 대신 Raspberry Pi 4의 GPIO 레지스터를 직접 제어한다. ioremap()으로 레지스터마다 물리 주소를 커널 가상 주소에 매핑하고, volatile 포인터로 레지스터를 읽거나 쓴다.

    #define GPIO_BASE_ADDR 0xFE200000

    /* buzzer_init() 내부 */
    gpfsel1 = (uint32_t*)ioremap(GPIO_BASE_ADDR | 0x04, 4);
    gpset0 = (uint32_t*)ioremap(GPIO_BASE_ADDR | 0x1C, 4);
    gpclr0 = (uint32_t*)ioremap(GPIO_BASE_ADDR | 0x28, 4);

| **레지스터 / 주소** | **기능**                            |
|---------------------|-------------------------------------|
| GPIO_BASE_ADDR      | GPIO 물리 시작 주소                 |
| GPFSEL1 (0x04)      | GPIO 10~19 기능 선택 (입력·출력 등) |
| GPSET0 (0x1C)       | 지정한 비트의 GPIO 출력 HIGH        |
| GPCLR0 (0x28)       | 지정한 비트의 GPIO 출력 LOW         |

## 4-1. GPIO 13 출력 설정

    #define BUZZER_FSEL_SHIFT 9     //(13 - 10) * 3 = 9

    *gpfsel1 = (*gpfsel1 & ~(0x7 << BUZZER_FSEL_SHIFT)) | (0x1 << BUZZER_FSEL_SHIFT);

GPFSEL1은 GPIO 10~19의 기능을 관리하며 핀마다 3비트를 사용한다. GPIO 13은 (13 − 10) × 3 = 9번 비트부터 3비트를 사용한다. 기존 3비트를 지운 뒤 1(출력)을 기록한다. 같은 레지스터의 다른 핀 설정은 그대로 유지된다.

## 4-2. buzzer_on() / buzzer_off() : 버저 켜기와 끄기

    //high -> 트랜지스터 on
    static void buzzer_on(void)
    {
        *gpset0 = (1 << BUZZER_PIN);
    }
    //low -> 트랜지스터 off
    static void buzzer_off(void){
        *gpclr0 = (1 << BUZZER_PIN);
    }

GPSET0의 13번 비트에 1을 쓰면 GPIO 13이 HIGH가 되어 버저가 울리고, GPCLR0의 13번 비트에 1을 쓰면 LOW가 되어 꺼진다. 0을 쓴 비트는 무시되므로 다른 핀에는 영향을 주지 않는다.

# 5. 지정 시간 울림

리듬 신호는 짧게 울리고 꺼져야 하므로, 버저를 켠 뒤 지정한 시간이 지나면 커널 타이머가 자동으로 끄도록 하였다.

    case BUZZER_BEEP:
    ms = (unsigned int) arg;
    if(ms == 0 || ms > BEEP_MAX_MS)
        return -EINVAL;
    hrtimer_cancel(&beep_timer);
    buzzer_on();
    hrtimer_start(&beep_timer, ms_to_ktime(ms), HRTIMER_MODE_REL);
    break;

ioctl()로 받은 값을 울릴 시간(ms)으로 사용한다. 0이거나 5000 ms를 넘으면 오류를 돌려준다. 이전 타이머를 취소한 뒤 버저를 켜고, 지정한 시간 뒤에 만료되도록 타이머를 시작한다. 함수는 바로 반환되므로 테스트 프로그램은 기다리지 않고 다음 신호를 준비할 수 있다.

## 5-1. beep_timer_cb() : 타이머 만료 시 버저 끄기

    //타이머 끝나면 버저 끄기
    static enum hrtimer_restart beep_timer_cb(struct hrtimer *timer)
    {
        buzzer_off();
        return HRTIMER_NORESTART;
    }

지정한 시간이 지나면 커널이 콜백을 호출해 버저를 끈다. HRTIMER_NORESTART를 반환하여 타이머는 한 번만 실행된다.

# 6. 커널 타이머 및 드라이버 동작 순서

    hrtimer_setup(&beep_timer, beep_timer_cb, CLOCK_MONOTONIC, HRTIMER_MODE_REL);

모듈 적재 시 hrtimer를 준비하고, 만료되면 beep_timer_cb()를 호출하도록 설정한다. 시간은 현재 시각 기준 상대 시간으로 지정한다. 주기적으로 반복하지 않고 BUZZER_BEEP 명령이 들어올 때마다 한 번씩 시작한다.

| **단계**                   | **실행 내용**                                                                  |
|----------------------------|--------------------------------------------------------------------------------|
| insmod → buzzer_init()     | register_chrdev(), /dev/buzzer 생성, 주소 매핑, GPIO 13 출력 설정, 타이머 준비 |
| open() → buzzer_open()     | 한 번에 한 프로그램만 장치를 열도록 제한                                       |
| write() / ioctl()          | 사용자 명령에 따라 켜기·끄기 또는 지정 시간 울림                               |
| close() → buzzer_release() | 타이머 취소, 버저 끄기, 사용 상태 해제                                         |
| rmmod → buzzer_exit()      | 타이머 취소, 버저 끄기, GPIO 입력 전환, iounmap(), 디바이스 해제               |

# 7. 디바이스 파일 제어 및 명령 처리

    if(copy_from_user(&val ,buff, 1))
        return -EFAULT;

    hrtimer_cancel(&beep_timer);
    if(val)
        buzzer_on();
    else
        buzzer_off();

register_chrdev()로 등록한 /dev/buzzer에 write()를 호출하면 buzzer_write()가 실행된다. 사용자 데이터 1바이트를 커널 영역으로 복사한 뒤 0이 아니면 켜고 0이면 끈다. 지정 시간 울림과 끄기는 ioctl() 명령으로 처리한다.

| **명령** | **write 1** | **write 0** | **BUZZER_BEEP** | **BUZZER_OFF** |
|----------|-------------|-------------|-----------------|----------------|
| 동작     | 켜기        | 끄기        | 지정 시간 울림  | 끄기           |

# 8. 단독 테스트 프로그램 및 결과

    int patterns[2][3] = {
        {500, 1000, 500},
        {1000, 500, 500},
    };
    /* 신호 출력 */
    ioctl(fd, BUZZER_BEEP, BEEP_MS);

buzzertest.c는 두 패턴의 신호 간격을 ms 단위로 설정한다. 각 신호는 100 ms 동안 울리며, 신호 4개를 패턴의 간격대로 재생한다. 이 밖에 켜기(on), 끄기(off), 지정 시간 울림(beep) 명령으로 개별 동작을 확인하였다. beep 300은 0.3초 울린 뒤 자동으로 꺼졌고, pattern 1, pattern2는 신호 4개가 설정한 간격대로 울리는 것을 확인 했다.
