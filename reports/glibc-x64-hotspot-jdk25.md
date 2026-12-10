---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 10:31:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 24 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 10 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 23-24 cores)</summary>

```
1796916356 24
1796916361 24
1796916366 24
1796916371 24
1796916376 24
1796916381 24
1796916386 23
1796916391 23
1796916396 23
1796916401 23
1796916406 23
1796916411 23
1796916416 23
1796916421 23
1796916426 23
1796916431 23
1796916436 24
1796916441 24
1796916446 24
1796916451 24
```
</details>

---

