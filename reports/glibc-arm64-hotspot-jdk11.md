---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 07:45:14 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 10 |
| Allocations | 44 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 41 |
| Sample Rate | 0.68/sec |
| Health Score | 42% |
| Threads | 12 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 56-64 cores)</summary>

```
1796906477 64
1796906482 64
1796906487 64
1796906492 64
1796906497 64
1796906502 64
1796906507 64
1796906512 64
1796906517 64
1796906522 64
1796906527 64
1796906532 64
1796906537 56
1796906542 56
1796906547 56
1796906552 56
1796906557 56
1796906562 56
1796906567 56
1796906572 56
```
</details>

---

