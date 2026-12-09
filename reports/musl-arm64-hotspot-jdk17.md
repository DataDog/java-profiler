---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 19:38:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 17 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 7 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 17-34 cores)</summary>

```
1796776482 17
1796776487 17
1796776492 17
1796776497 17
1796776502 17
1796776507 17
1796776512 17
1796776517 17
1796776522 17
1796776527 17
1796776532 17
1796776537 17
1796776542 17
1796776547 17
1796776552 17
1796776557 17
1796776562 17
1796776567 17
1796776572 17
1796776577 17
```
</details>

---

