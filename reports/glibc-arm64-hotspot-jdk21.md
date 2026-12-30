---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-30 05:54:02 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 8 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1798627832 59
1798627837 59
1798627842 59
1798627847 59
1798627852 64
1798627857 64
1798627862 64
1798627867 64
1798627872 64
1798627877 64
1798627882 64
1798627887 64
1798627892 64
1798627897 54
1798627902 54
1798627907 54
1798627912 54
1798627917 54
1798627922 54
1798627927 54
```
</details>

---

