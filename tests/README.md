# 장치별 단독 테스트

세 장치의 테스트 소스와 `Makefile`이 이 폴더에 있습니다. 각 테스트는 해당 드라이버만 로드하면 실행할 수 있고, 통합 앱의 정답 패턴과는 별개로 같은 두 패턴(`500/1000/500 ms`, `1000/500/500 ms`)을 씁니다.

## 빌드

드라이버(`.ko`)는 [루트 README](../README.md#빌드-및-실행)의 방법으로 빌드합니다. 테스트 프로그램은 정적 링크로 빌드합니다.

```bash
# PC에서 교차 빌드
make -C tests CROSS_COMPILE=aarch64-linux-gnu-

# Pi에서 직접 빌드
make -C tests
```

`buttontest`, `buzzertest`, `matrixtest`가 만들어집니다. 실행 파일은 커밋하지 않습니다(`.gitignore`). `.ko`와 실행 파일을 Pi의 같은 폴더로 옮긴 뒤 그 폴더에서 실행합니다. 이전 모듈을 교체할 때는 실행 중인 테스트를 종료한 뒤 `sudo rmmod <이름>`으로 내립니다.

## 버튼

```bash
sudo insmod ./button.ko
ls -l /dev/button
sudo ./buttontest
```

- **중복 입력 확인:** 한 번 눌러 1초간 유지한 뒤 떼도 한 번만 감지되어야 합니다. 다음 누름에 두 번째 입력이 잡히는 것을 확인하고 `Ctrl+C`로 끝냅니다.
- **간격 확인:** 다시 실행하고 120 BPM 메트로놈의 1·2·4·5박에 누릅니다. 안내에 따라 4번 누르면 간격 3개와 `결과: 성공/실패`를 출력합니다. 목표는 `500 / 1000 / 500 ms`, 구간별 허용 오차는 `±200 ms`입니다.
- **기존 결과:** `460 / 956 / 504 ms`, `480 / 996 / 524 ms`로 두 차례 모두 허용 범위를 충족했습니다. 최대 절대 오차는 44 ms이며, 사람의 입력 오차를 포함합니다. 최종 조립 후에는 같은 절차로 다시 확인합니다.

자세한 설명과 결과는 [버튼 설명서](../docs/button.md)를 봅니다.

## 버저

```bash
sudo insmod ./buzzer.ko
sudo ./buzzertest on            # 켜기 (Enter로 종료)
sudo ./buzzertest off           # 끄기
sudo ./buzzertest beep 300      # 300 ms 울림 (1~5000)
sudo ./buzzertest pattern 1     # 패턴 1 또는 2, 신호 4번
```

결과와 회로는 [버저 설명서](../docs/buzzer.md)를 봅니다.

## 매트릭스

```bash
sudo insmod ./matrix.ko
ls -l /dev/matrix
sudo ./matrixtest              # 패턴 1, 2 순차 재생
echo 1 | sudo tee /dev/matrix  # 중앙 사각형
echo 2 | sudo tee /dev/matrix  # 입력 시작
echo 3 | sudo tee /dev/matrix  # 성공(O)
echo 4 | sudo tee /dev/matrix  # 실패(X)
echo 0 | sudo tee /dev/matrix  # 전체 소등
```

두 가지 리듬 패턴을 순차적으로 재생하여 시각 신호, 입력 시작 표시, 성공(O) 및 실패(X) 화면을 확인합니다. 개별 명령어를 통해 각 화면의 정상 출력 여부도 확인할 수 있습니다. 자세한 동작 원리와 테스트 결과는 [매트릭스 설명서](../docs/matrix.md)를 참고합니다.
