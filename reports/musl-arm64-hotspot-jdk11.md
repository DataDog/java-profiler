---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:32:19 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 11 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (8 unique values: 30-42 cores)</summary>

```
1796833462 30
1796833467 31
1796833472 31
1796833477 31
1796833482 36
1796833487 36
1796833492 35
1796833497 35
1796833502 34
1796833507 34
1796833512 36
1796833517 36
1796833522 36
1796833527 36
1796833532 36
1796833537 37
1796833542 37
1796833547 37
1796833552 37
1796833557 37
```
</details>

---

