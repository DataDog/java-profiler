---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 12:01:00 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 8 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796835420 30
1796835425 30
1796835430 30
1796835435 30
1796835440 30
1796835445 30
1796835450 30
1796835455 30
1796835460 30
1796835465 30
1796835470 30
1796835475 30
1796835480 30
1796835485 30
1796835490 30
1796835495 30
1796835500 30
1796835505 30
1796835510 30
1796835515 30
```
</details>

---

