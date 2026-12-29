---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-29 05:53:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 12 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (5 unique values: 36-48 cores)</summary>

```
1798541296 39
1798541301 39
1798541306 39
1798541311 39
1798541316 39
1798541321 39
1798541326 39
1798541331 39
1798541336 39
1798541341 39
1798541346 39
1798541351 39
1798541356 39
1798541361 39
1798541366 48
1798541371 48
1798541376 42
1798541381 42
1798541386 42
1798541392 36
```
</details>

---

