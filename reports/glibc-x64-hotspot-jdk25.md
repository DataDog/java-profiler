---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-02 06:08:18 EST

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
| CPU Cores (start) | 52 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 70 |
| Sample Rate | 1.17/sec |
| Health Score | 73% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 52-58 cores)</summary>

```
1796209410 52
1796209415 52
1796209420 52
1796209425 52
1796209430 52
1796209435 52
1796209440 52
1796209445 52
1796209450 52
1796209455 52
1796209460 52
1796209465 52
1796209470 52
1796209475 52
1796209480 52
1796209485 52
1796209490 56
1796209495 56
1796209500 56
1796209505 56
```
</details>

---

