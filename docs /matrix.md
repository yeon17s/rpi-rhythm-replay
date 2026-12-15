# 1. 드라이버 역할 및 구현 파일

화면·소리 리듬 복제기에서 첫 번째와 세 번째 신호의 시각 단서를 표시하고, 입력 시작(▶), 성공(O), 실패(X), 전체 소등 화면을 출력한다. 매트릭스 커널 드라이버와 단독 테스트 프로그램을 작성하여 실제 출력 동작을 확인하였다.

| **파일**     | **역할**                                      |
|--------------|-----------------------------------------------|
| matrix.c     | GPIO 직접 제어, 화면 패턴 저장 및 주기적 스캔 |
| Makefile     | 커널 모듈 빌드 설정 (matrix.ko 생성)          |
| matrixtest.c | 두 가지 리듬 패턴과 화면 출력 단독 검증       |

# 2. 사용 부품 및 GPIO 핀 배치

Raspberry Pi 4B, GPIO EXTENSION BOARD, 788BS 8×8 도트 매트릭스 단품, COL 전류 제한 저항(설계값 1 kΩ × 8), 브레드보드 및 점퍼선을 사용한다. GPIO 번호는 최종 설계 메모의 BCM 번호를 기준으로 한다.

| **구분** | **788BS 핀** | **BCM GPIO** | **구분** | **788BS 핀** | **BCM GPIO** |
|----------|--------------|--------------|----------|--------------|--------------|
| ROW 1    | 9            | 4            | COL 1    | 13           | 18           |
| ROW 2    | 14           | 17           | COL 2    | 3            | 23           |
| ROW 3    | 8            | 27           | COL 3    | 4            | 24           |
| ROW 4    | 12           | 22           | COL 4    | 10           | 25           |
| ROW 5    | 1            | 10           | COL 5    | 6            | 8            |
| ROW 6    | 7            | 9            | COL 6    | 11           | 7            |
| ROW 7    | 2            | 11           | COL 7    | 15           | 12           |
| ROW 8    | 5            | 5            | COL 8    | 16           | 16           |

# 3. 하드웨어 구동 원리

788BS는 8개 행(ROW)과 8개 열(COL)의 조합으로 64개 LED를 제어한다. 공통 애노드 방식으로 ROW를 HIGH, COL을 LOW로 설정하면 해당 교차점의 LED가 점등된다. ROW는 GPIO에 직접 연결하고, 각 COL에는 직렬 저항을 두어 전류를 제한한다.

매트릭스에 별도의 3.3V·5V·GND 전원선을 연결하지 않고 GPIO 출력 사이의 전압 차이로 점등한다. 한 번에 최대 2개의 LED만 점등하도록 스캔을 분할해 ROW의 전류 집중을 줄였다.

# 4. GPIO 레지스터 직접 제어

외부 GPIO 라이브러리 대신 Raspberry Pi 4의 GPIO 레지스터를 직접 제어한다. ioremap()으로 물리 주소를 커널 가상 주소에 매핑하고 readl(), writel()로 레지스터를 읽거나 쓴다.

    #define GPIO_BASE 0xFE200000
    #define GPIO_SIZE 0x1000
    #define GPSET0 0x1C
    #define GPCLR0 0x28

    /* matrix_init() 내부 */
    gpio_base = ioremap(GPIO_BASE, GPIO_SIZE);

| **레지스터 / 주소**          | **기능**                      |
|------------------------------|-------------------------------|
| GPIO_BASE                    | GPIO 물리 시작 주소           |
| GPFSEL0~2 (0x00, 0x04, 0x08) | GPIO 기능 선택 (입력·출력 등) |
| GPSET0 (0x1C)                | 지정한 비트의 GPIO 출력 HIGH  |
| GPCLR0 (0x28)                | 지정한 비트의 GPIO 출력 LOW   |

## 4-1. gpio_mode() : GPIO 기능 설정

    static void gpio_mode(unsigned int pin, unsigned int mode)
    {
        unsigned int reg = (pin / 10) * 4;
        unsigned int shift = (pin % 10) * 3;
        u32 value;
        value = readl(gpio_base + reg);
        value &= ~(7U << shift);
        value |= mode << shift;
        writel(value, gpio_base + reg);
    }

GPFSEL 레지스터 하나는 GPIO 10개의 기능을 관리하며 핀마다 3비트를 사용한다. pin / 10으로 레지스터를 선택하고 (pin % 10) × 3으로 해당 비트 위치를 계산한다. 기존 3비트를 지운 뒤 mode 값을 기록한다. 0은 입력, 1은 출력이다.

## 4-2. matrix_clear() : 화면 소등 및 고스팅 방지

    static void matrix_clear(void)
    {
        writel(row_mask, gpio_base + GPCLR0);
        writel(col_mask, gpio_base + GPSET0);
    }

row_mask와 col_mask는 각 GPIO 번호의 비트를 OR 연산으로 묶은 값이다. 모든 ROW를 LOW, 모든 COL을 HIGH로 설정하여 기존 출력을 끈다. 스캔 시 행을 바꾸기 전에 이 함수를 호출해 원하지 않는 LED가 켜지는 고스팅 현상을 줄인다.

# 5. 비트 패턴 및 멀티플렉싱

화면 5개를 patterns\[5\]\[8\] 배열에 저장한다. 한 행은 8비트(1바이트)로 나타내며, 비트가 1이면 점등 대상이다. 예를 들어 0x3C(00111100)는 해당 행의 가운데 LED 4개를 의미한다.

    static const unsigned char patterns[5][8] = {
        {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
        {0x00,0x00,0x3C,0x3C,0x3C,0x3C,0x00,0x00},
        {0x10,0x18,0x1C,0x1E,0x1E,0x1C,0x18,0x10},
        {0x00,0x3C,0x42,0x42,0x42,0x42,0x3C,0x00},
        {0x81,0x42,0x24,0x18,0x18,0x24,0x42,0x81}
    };

## 5-1. matrix_scan() : 행·열 스캔의 핵심

    matrix_clear();
    if (current_row == 0 && scan_phase == 0)
        frame_pattern = READ_ONCE(current_pattern);
    data = patterns[frame_pattern][current_row];
    total = hweight8(data);
    for (col = 0; col < 8; col++) {
        if (!(data & (0x80 >> col)))
            continue;
        if (total <= 2 || index / 2 == scan_phase) {
            if (selected < 2) {
                active_cols |= 1U << col_pins[col];
                selected++;
            }
        }
        index++;
    }

프레임 시작 시 출력할 패턴을 읽어 화면 도중 패턴이 섞이지 않도록 한다. hweight8()은 행 데이터의 1 비트 개수를 계산한다. 0x80을 오른쪽으로 이동하며 각 열의 점등 여부를 확인하고, 한 구간에 최대 두 개의 열만 선택한다.

    if (active_cols != 0) {
        writel(active_cols, gpio_base + GPCLR0);
        writel(1U << row_pins[current_row], gpio_base + GPSET0);
    }
    scan_phase++;
    if (scan_phase >= 2) {
        scan_phase = 0;
        current_row = (current_row + 1) % 8;
    }

선택한 COL을 LOW로 설정한 뒤 현재 ROW를 HIGH로 설정한다. 한 행에서 점등 대상이 3~4개이면 두 구간으로 나누고, 2개 이하이면 두 구간에서 같은 LED를 켠다. 현재 패턴은 행당 최대 4개를 점등하므로 두 구간으로 처리할 수 있다.

# 6. 커널 타이머 및 드라이버 동작 순서

    #define SCAN_INTERVAL 500000
    hrtimer_setup(&matrix_timer, matrix_scan,
                  CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    hrtimer_start(&matrix_timer, ns_to_ktime(SCAN_INTERVAL),
                  HRTIMER_MODE_REL);
    /* matrix_scan() 마지막 부분 */
    hrtimer_forward_now(timer, ns_to_ktime(SCAN_INTERVAL));
    return HRTIMER_RESTART;

hrtimer는 0.5ms(500,000ns)마다 matrix_scan()을 호출하도록 설정한다. 한 행은 두 구간(1ms), 전체 8행은 8ms로 이론상 화면 갱신율은 125Hz이다. 실제 갱신 시간은 커널 타이머 지연에 따라 달라질 수 있다. 별도의 GPIO 인터럽트 핸들러와 데이터 큐는 사용하지 않았다.

| **단계**                 | **실행 내용**                                         |
|--------------------------|-------------------------------------------------------|
| insmod → matrix_init()   | 주소 매핑, GPIO 초기화, misc_register(), 타이머 시작  |
| matrix_scan()            | 명령 수신과 별개로 주기적인 화면 스캔 반복            |
| write() → matrix_write() | 사용자 명령 검사 후 current_pattern 변경              |
| rmmod → matrix_exit()    | 타이머 중지, 디바이스 해제, GPIO 입력 전환, iounmap() |

# 7. 디바이스 파일 제어 및 명령 처리

    if (copy_from_user(data, buf, count))
        return -EFAULT;
    if (data[0] < '0' || data[0] > '4')
        return -EINVAL;
    if (count == 2 && data[1] != '\n')
        return -EINVAL;
    WRITE_ONCE(current_pattern, data[0] - '0');

misc_register()로 등록한 /dev/matrix에 write()를 호출하면 matrix_write()가 실행된다. 사용자 데이터를 커널 영역으로 복사하고 유효한 명령을 확인한 뒤 문자 숫자를 정수로 변환한다. READ_ONCE와 WRITE_ONCE는 타이머와 쓰기 함수가 공유하는 패턴 변수의 단일 접근을 보장하기 위해 사용한다.

| **명령** | **0** | **1**  | **2**     | **3**   | **4**   |
|----------|-------|--------|-----------|---------|---------|
| 출력     | 소등  | 사각형 | 입력 시작 | 성공(O) | 실패(X) |

# 8. 단독 테스트 프로그램 및 결과

    static const int rhythm_patterns[2][3] = {
        {500, 1000, 500}, {1000, 500, 500}
    };
    /* 개별 출력 확인 */
    write(fd, &command, 1);

matrixtest.c는 두 패턴의 신호 간격을 ms 단위로 설정한다. 각 신호는 200ms이며 1·3번째만 사각형을 점등하고 2·4번째는 소등한다. 이후 시작 표시 3초, 결과 표시 2초, 전체 소등 순서로 동작한다. 첫 패턴은 O, 두 번째는 X를 표시하도록 지정했다.
