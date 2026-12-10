---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ❌ FAIL

**Date:** 2026-12-10 09:31:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 0 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 1 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (2 unique values: 68-96 cores)</summary>

```
1796912805 68
1796912810 68
1796912815 68
1796912820 68
1796912825 68
1796912830 68
1796912835 68
1796912840 68
1796912845 68
1796912850 68
1796912855 68
1796912860 68
1796912865 68
1796912870 68
1796912875 68
1796912880 68
1796912885 68
1796912890 68
1796912895 68
1796912900 68
```
</details>

---

