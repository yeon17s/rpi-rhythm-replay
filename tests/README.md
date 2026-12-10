# 장치별 단독 테스트

## 버튼 — 현재 실행 대상

레포 루트에서 기존 `button.c`, 커널 모듈용 `Makefile`, `buttontest.c`를 README에 적힌 위치에 둔 후 빌드합니다. 커널 모듈용 Makefile은 대상 Pi에서 실행 중인 커널과 일치하는 커널 빌드 트리를 가리켜야 합니다.

```bash
# 빌드 VM: 기존 Makefile의 커널 트리와 교차 컴파일 설정 확인 후 실행
make -C drivers/button
aarch64-linux-gnu-gcc -std=c11 -Wall -Wextra -O2 -o tests/buttontest tests/buttontest.c
```

`drivers/button/button.ko`와 `tests/buttontest`를 Pi의 같은 폴더로 옮긴 뒤 그 폴더에서 실행합니다. 이전 모듈을 교체할 때는 실행 중인 테스트를 종료한 뒤 `sudo rmmod button`으로 기존 모듈을 내립니다.

```bash
sudo insmod ./button.ko
ls -l /dev/button
sudo ./buttontest
```

- **중복 입력 확인:** 한 번 눌러 1초간 유지한 뒤 떼도 한 번만 감지되어야 합니다. 다음 누름에 두 번째 입력이 잡히는 것을 확인하고 `Ctrl+C`로 끝냅니다.
- **간격 확인:** 다시 실행하고 120 BPM 메트로놈의 1·2·4·5박에 누릅니다. 목표는 `500 / 1000 / 500 ms`, 구간별 허용 오차는 `±200 ms`입니다.
- **기존 결과:** `460 / 956 / 504 ms`, `480 / 996 / 524 ms`로 두 차례 모두 허용 범위를 충족했습니다. 최대 절대 오차는 44 ms이며, 사람의 입력 오차를 포함합니다. 최종 조립 후에는 같은 절차로 다시 확인합니다.

## 매트릭스·버저 — 단독 동작 기록 있음, 소스 추가 예정

[매트릭스 설명서](../docs/matrix.md)와 [버저 설명서](../docs/buzzer.md)에 단독 테스트 내용이 기록되어 있습니다. 팀원이 `matrixtest.c`, `buzzertest.c`와 해당 드라이버를 올린 뒤 이 레포에서 재현할 빌드·실행 명령을 추가합니다. 각 단독 테스트의 패턴은 통합 앱의 정답 패턴과 별개입니다.
