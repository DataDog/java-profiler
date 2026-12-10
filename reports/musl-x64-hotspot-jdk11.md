---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:31:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 45-54 cores)</summary>

```
1796916325 54
1796916330 54
1796916335 47
1796916340 47
1796916345 47
1796916350 47
1796916355 47
1796916360 45
1796916365 45
1796916370 45
1796916375 45
1796916380 45
1796916385 45
1796916390 47
1796916396 47
1796916401 47
1796916406 47
1796916411 47
1796916416 47
1796916421 47
```
</details>

---

