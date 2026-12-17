---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 21:23:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 49 |
| Sample Rate | 0.82/sec |
| Health Score | 51% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 49-64 cores)</summary>

```
1797473840 49
1797473845 49
1797473850 49
1797473855 49
1797473860 49
1797473865 59
1797473870 59
1797473875 59
1797473880 59
1797473885 64
1797473890 64
1797473895 64
1797473900 64
1797473905 64
1797473910 64
1797473915 64
1797473920 64
1797473925 64
1797473930 64
1797473935 64
```
</details>

---

