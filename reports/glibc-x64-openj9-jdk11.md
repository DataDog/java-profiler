---
layout: default
title: glibc-x64-openj9-jdk11
---

## glibc-x64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-10 00:03:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 92 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 10 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 6 |
| Sample Rate | 0.10/sec |
| Health Score | 6% |
| Threads | 5 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 62-92 cores)</summary>

```
1796878799 62
1796878805 62
1796878810 62
1796878815 62
1796878820 62
1796878825 64
1796878830 64
1796878835 64
1796878840 64
1796878845 64
1796878850 64
1796878855 62
1796878860 62
1796878865 62
1796878870 62
1796878875 62
1796878880 62
1796878885 90
1796878890 90
1796878895 90
```
</details>

---

