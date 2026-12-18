# ThereminSaw — 테레민 · 톱 악기 VST3 신서사이저

테레민과 톱 악기(musical saw) 소리를 내는 모노포닉 VST3 악기 플러그인입니다.
JUCE 프레임워크 기반 C++ 프로젝트이며, DAW에서 VST3 악기로 사용하거나
Standalone 앱으로 단독 실행할 수 있습니다.

- **테레민 모드**: 사인파 + 부드러운 배음, 로우패스 필터, 매끄러운 글리산도
- **톱 악기 모드**: 사인파 + 옅은 배음 + 활 노이즈, 톱날이 휘는 듯한 탄성 벤딩
- MIDI 노트 + 피치벤드(±12반음)로 글리산도 연주, 레가토 지원
- 플러그인 화면의 XY 패드(가로 음높이 · 세로 볼륨)를 드래그해서 바로 연주
- 비브라토, 글라이드, 활 노이즈, 배음 블렌드, 리버브, 옥타브 이동, 마스터 볼륨
- 모든 파라미터는 DAW 오토메이션과 프로젝트 저장/복원을 지원합니다

---

## 빌드 방법

VST3 플러그인은 컴파일된 바이너리라서, 소스 프로젝트를 한 번 빌드해야
`.vst3` 파일이 나옵니다. 아래 세 가지 방법 중 하나를 고르세요.

### 방법 1. Windows에서 직접 빌드 (가장 일반적)

필요한 것:

- **Visual Studio 2022** (무료 Community 가능) — 설치 시
  "C++를 사용한 데스크톱 개발" 워크로드 선택
- **CMake** — https://cmake.org/download/ (설치 시 PATH 추가 옵션 체크)
- 인터넷 연결 (처음 빌드할 때 JUCE를 자동으로 내려받습니다)

순서:

1. 이 프로젝트 폴더에서 `build_windows.bat`를 더블클릭합니다.
2. 빌드가 끝나면 아래 파일이 생깁니다.
   - VST3: `build\ThereminSaw_artefacts\Release\VST3\ThereminSaw.vst3`
   - Standalone: `build\ThereminSaw_artefacts\Release\Standalone\ThereminSaw.exe`
3. 스크립트 마지막에 물어볼 때 `Y`를 누르면 VST3 폴더로 복사해 줍니다.
   (관리자 권한이 필요하면 파일을 우클릭 → "관리자 권한으로 실행")

### 방법 2. GitHub Actions로 빌드해서 받기 (설치 없이)

Visual Studio를 깔고 싶지 않다면 GitHub의 무료 빌드 서버를 쓸 수 있습니다.

1. GitHub에 새 저장소(repository)를 만들고 이 프로젝트 파일들을 올립니다.
   (`.github/workflows/build.yml` 포함)
2. 저장소의 **Actions** 탭에서 "Build ThereminSaw VST3" 워크플로가
   자동으로 실행됩니다. (수동 실행도 가능: Run workflow)
3. 빌드가 끝나면 실행 결과 페이지 아래 **Artifacts**에서
   `ThereminSaw-VST3-Windows`를 내려받습니다.
4. 압축을 풀어 나온 `ThereminSaw.vst3` 폴더를
   `C:\Program Files\Common Files\VST3\`에 복사합니다.

### 방법 3. macOS / Linux에서 빌드

```bash
./build_unix.sh
```

- macOS: Xcode Command Line Tools 필요. 결과물을
  `~/Library/Audio/Plug-Ins/VST3/`에 복사
- Linux: gcc/clang + CMake 필요. 결과물을 `~/.vst3/`에 복사

---

## DAW에 설치하고 불러오기

VST3는 "파일 하나"가 아니라 `ThereminSaw.vst3`라는 **폴더**입니다.
폴더째로 아래 위치에 복사한 뒤 DAW에서 플러그인을 재검색하세요.

| OS | 복사 위치 |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3\` |
| macOS | `~/Library/Audio/Plug-Ins/VST3/` |
| Linux | `~/.vst3/` |

- **Cubase**: 스튜디오 → VST 플러그인 관리자 → 재검색. 악기 트랙 추가 시
  "ThereminSaw" 선택
- **FL Studio**: Options → Manage plugins → Find installed plugins.
  채널 랙에서 악기로 추가
- **Ableton Live**: 환경설정 → Plug-Ins에서 VST3 폴더 사용 켜기 →
  브라우저의 Plug-Ins에서 ThereminSaw를 MIDI 트랙에 드래그
- **Reaper**: Options → Preferences → VST → Re-scan.
  트랙 FX에서 VST3i: ThereminSaw 선택
- **Studio One / Cakewalk 등**: 플러그인 재검색 후 악기 목록에서 선택

> 참고: VST3를 지원하지 않는 구형 DAW나 Pro Tools(AAX 전용)에서는
> 사용할 수 없습니다. 대부분의 최신 DAW는 VST3를 지원합니다.

---

## 사용법

### 연주

- **MIDI 키보드/피아노 롤**: 노트를 누르면 소리가 나고, 다음 노트를
  레가토로 이으면 글라이드 시간만큼 미끄러지듯 이동합니다.
- **피치벤드 휠**: ±12반음(한 옥타브)까지 움직여 테레민/톱 특유의
  긴 글리산도를 만들 수 있습니다.
- **XY 패드**: 플러그인 화면의 패드를 드래그하면 가로 위치가 음높이
  (C3~C6), 세로 위치가 볼륨(위쪽이 큼)이 됩니다. 마우스를 떼면 멈춥니다.
- 화면 오른쪽 위에 현재 음이름, 센트 편차, 주파수가 표시됩니다.

### 파라미터

| 파라미터 | 설명 |
|---|---|
| 모드 | 테레민 / 톱 악기 전환 |
| 비브라토 속도 | 0.1~10 Hz. 소리가 나는 동안 서서히 들어갑니다 |
| 비브라토 깊이 | 0~100 cents |
| 글라이드 | 음 이동 시간(포르타멘토). 톱 모드에서는 탄성 벤딩으로 동작 |
| 활 노이즈 | 톱 모드의 활 긁는 소리 양 (테레민에서는 옅은 공기감) |
| 배음 블렌드 | 배음을 섞어 음색을 밝게 |
| 리버브 | 공간감 믹스 |
| 옥타브 이동 | -2 ~ +2 옥타브 |
| 마스터 볼륨 | 최종 출력 볼륨 |

### 추천 세팅

- **클래식 테레민**: 모드=테레민, 글라이드 0.06~0.12초, 비브라토 5.5Hz/25cents,
  배음 0.3, 리버브 0.4
- **SF 영화 테레민**: 글라이드 0.2초 이상, 비브라토 깊이 40cents, 리버브 0.6
- **톱 솔로**: 모드=톱 악기, 글라이드 0.25초, 활 노이즈 0.35,
  비브라토 5Hz/30cents, 리버브 0.5

---

## 프로젝트 구조

```
ThereminSaw/
├─ CMakeLists.txt            # JUCE FetchContent + VST3/Standalone 타깃
├─ Source/
│  ├─ PluginProcessor.h/.cpp # 오디오 엔진 (신스, MIDI, 리버브, 파라미터)
│  └─ PluginEditor.h/.cpp    # UI (XY 패드, 슬라이더)
├─ build_windows.bat         # Windows 원클릭 빌드
├─ build_unix.sh             # macOS/Linux 빌드
└─ .github/workflows/build.yml  # GitHub Actions 자동 빌드
```

## 라이선스 주의 (JUCE)

이 프로젝트는 JUCE 프레임워크를 사용합니다. JUCE는 개인 사용·학습 등
일정 조건에서는 무료로 쓸 수 있지만, **상업적으로 배포/판매**하려면
JUCE 라이선스 조건(무료 티어의 매출 상한, GPLv3 의무, 또는 유료 라이선스)을
확인해야 합니다. 자세한 내용은 https://juce.com/get-juce 를 참고하세요.
본인 DAW에서 개인적으로 사용하는 것은 문제없습니다.
