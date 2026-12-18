---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 12:42:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 7 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 39-48 cores)</summary>

```
1797615440 44
1797615445 44
1797615450 44
1797615455 44
1797615460 44
1797615465 44
1797615470 44
1797615475 44
1797615480 44
1797615485 39
1797615490 39
1797615495 39
1797615500 39
1797615505 39
1797615510 39
1797615515 39
1797615520 39
1797615525 39
1797615530 39
1797615535 39
```
</details>

---

