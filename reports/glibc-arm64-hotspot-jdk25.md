---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:32:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 554 |
| Sample Rate | 9.23/sec |
| Health Score | 577% |
| Threads | 10 |
| Allocations | 403 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 13 |
| Allocations | 60 |

<details>
<summary>CPU Timeline (3 unique values: 42-59 cores)</summary>

```
1796642790 59
1796642795 59
1796642800 59
1796642805 59
1796642810 59
1796642815 59
1796642820 59
1796642825 47
1796642830 47
1796642835 47
1796642840 47
1796642845 47
1796642850 47
1796642855 47
1796642860 47
1796642865 47
1796642870 42
1796642875 42
1796642880 42
1796642885 42
```
</details>

---

