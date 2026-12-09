---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 13:15:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 60-82 cores)</summary>

```
1796839845 62
1796839850 62
1796839855 62
1796839860 62
1796839865 62
1796839870 62
1796839875 62
1796839880 60
1796839885 60
1796839890 60
1796839895 60
1796839900 60
1796839905 60
1796839910 60
1796839915 60
1796839920 60
1796839925 60
1796839930 60
1796839935 60
1796839940 60
```
</details>

---

