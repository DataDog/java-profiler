---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 14:51:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 61 |
| Sample Rate | 1.02/sec |
| Health Score | 64% |
| Threads | 11 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (7 unique values: 54-62 cores)</summary>

```
1796672840 61
1796672845 62
1796672850 62
1796672855 62
1796672860 59
1796672865 59
1796672870 59
1796672875 59
1796672880 56
1796672885 56
1796672890 56
1796672895 56
1796672900 54
1796672905 54
1796672910 54
1796672915 54
1796672920 54
1796672925 54
1796672930 54
1796672935 54
```
</details>

---

