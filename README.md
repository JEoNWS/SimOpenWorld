# SimOpenWorld

오픈월드 RPG에 들어갈 시스템을 작은 단계로 하나씩 만드는 1인 프로젝트입니다. 엔진은 Unreal Engine 5.9, C++.

| 단계 | 내용 | 상태 |
|---|---|---|
| 1 | 절차적 월드 생성 (WorldGen 플러그인) | 진행 중 (M4) |
| 2 | 코어 플레이어 | 예정 |
| 3 | RPG 시스템 | 예정 |
| 4 | 통합 오픈월드 데모 | 예정 |

## 1단계: 절차적 월드 생성

펄어비스가 붉은사막에서 발표한 방식을 작은 규모로 따라 합니다. 작은 샘플 지역을 먼저 손으로 다듬고, 거기서 뽑은 규칙을 넓은 땅에 자동으로 펼친 뒤, 랜드마크와 길 주변은 다시 손으로 보정합니다. 사실성보다 가독성(보이면 갈 수 있어야 한다)을 우선합니다.

- 범위: 4×4km, 바이옴 3~4개, 랜드마크 3~5곳
- 생성 시점: 에디터에서 생성 후 레벨에 저장 (런타임 생성 없음)
- 도구: UE PCG 프레임워크 + C++. Houdini는 최종 통합 단계에서 도입

### 마일스톤

1. **M1 프로젝트 뼈대**: 프로젝트, WorldGen 플러그인, 시드 구조, 하이트맵 내보내기 경로
2. **M2 지형**: 노이즈 하이트맵(fBm, Ridged, Domain Warp) → Landscape, 침식
3. **M3 바이옴**: 고도/경사/습도 맵 → 바이옴 마스크, 규칙은 DataAsset
4. **M4 산포**: 바이옴별 PCG 그래프, 커스텀 C++ PCG 노드
5. **M5 길과 랜드마크**: A* 도로, 랜드마크 주변 밀도 조절과 시야 확보
6. **M6 스트리밍과 마무리**: World Partition 파티션 생성, 디버그 툴, 데모 영상

### 설계 원칙

- **시드 하나로 재현**: `UWorldGenSettings::WorldSeed`에서 단계별 시드를 파생합니다(`FWorldGenRandom`). 산포를 바꿔도 지형은 바뀌지 않고, World Partition 셀별 시드는 생성 순서와 무관합니다. `FName` 해시는 세션마다 달라서 쓰지 않습니다.
- **데이터 우선**: 각 단계는 Landscape를 직접 건드리지 않고 `FWorldGenHeightfield` 같은 순수 그리드를 주고받습니다. 테스트가 쉽고, `.r16`/마스크 텍스처로 Houdini에 그대로 넘길 수 있습니다.
- **플러그인**: 4단계 통합 프로젝트에 `Plugins/WorldGen`만 복사해 넣을 수 있게 게임 모듈과 분리했습니다.

## 구조

```
SimOpenWorld.uproject
Source/SimOpenWorld/            게임 모듈 (2단계부터 사용)
Plugins/WorldGen/
  Source/WorldGen/              런타임 모듈
    Public/WorldGenRandom.h       단계/셀별 결정적 시드
    Public/WorldGenHeightfield.h  높이 그리드, .r16 내보내기
    Public/WorldGenSettings.h     월드 설정 DataAsset
    Public/WorldGenManager.h      레벨에 두는 생성 액터
    Public/WorldGenScatter.h      산포 규칙 (M4)
    Public/WorldGenScatterSet.h   산포 규칙 DataAsset (M4)
    Private/WorldGenPCGNodes.*    커스텀 PCG 노드: WorldGen Biome Sample, WorldGen Scatter (M4)
    Private/Tests/                자동화 테스트
  Source/WorldGenEditor/        에디터 툴 모듈 (M6)
```

## 빌드와 실행

1. Rider로 `SimOpenWorld.uproject`를 엽니다. (Visual Studio라면 uproject 우클릭 → Generate Visual Studio project files)
2. 실행 설정 `SimOpenWorld` / `Development Editor` / `Win64` → ▶ Run
3. 에디터에서 콘텐츠 브라우저 → Miscellaneous → Data Asset → `WorldGenSettings` 생성 (저장소에는 `Content/DA_WorldGen`이 있음)
4. 레벨에 `WorldGenManager`를 놓고 Settings에 지정 → Details 패널의 **Generate**, **Export Heightmap**
5. `Saved/WorldGen/Height_<Seed>.png`로 바로 확인하거나, `.r16`을 Landscape 모드 → New → Import from File로 불러오기
6. 테스트: Tools → Test Automation → `WorldGen`

C++ 파일을 새로 추가했을 때는 에디터를 닫고 전체 빌드하세요. 기존 파일 수정은 Live Coding(`Ctrl+Alt+F11`)으로 충분합니다.

## 공부 노트

마일스톤마다 `docs/study/`에 "왜 이렇게 설계했는지"와 관련 언리얼 개념, 직접 해볼 과제를 정리합니다.

- [M1: 프로젝트 뼈대](docs/study/M1.md)
- [M2 과제: 노이즈 지형과 침식](docs/study/M2.md) (우석님이 직접 구현)
- [M3 과제: 바이옴](docs/study/M3.md) (우석님이 직접 구현, 단계별 그림 확인)
- [M4 과제: 산포](docs/study/M4.md) (우석님이 직접 구현, 커스텀 PCG 노드와 샘플 → 확장)

## Git LFS

`.uasset`, `.umap` 등 바이너리는 Git LFS로 관리합니다. 처음 클론 후 `git lfs install`을 한 번 실행하세요. GitHub 무료 LFS 용량은 1GB라서, 큰 메가스캔 에셋은 저장소에 넣지 않는 것을 권장합니다.
