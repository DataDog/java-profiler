---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 07:17:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1721 |
| Sample Rate | 28.68/sec |
| Health Score | 1792% |
| Threads | 15 |
| Allocations | 813 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1954 |
| Sample Rate | 32.57/sec |
| Health Score | 2036% |
| Threads | 19 |
| Allocations | 880 |

<details>
<summary>CPU Timeline (2 unique values: 42-59 cores)</summary>

```
1796818412 42
1796818417 42
1796818422 42
1796818427 42
1796818432 42
1796818437 42
1796818442 42
1796818447 42
1796818452 42
1796818457 42
1796818462 59
1796818467 59
1796818472 59
1796818477 59
1796818482 59
1796818487 59
1796818492 59
1796818497 59
1796818502 59
1796818507 59
```
</details>

---

