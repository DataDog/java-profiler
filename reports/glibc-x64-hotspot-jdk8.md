---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ❌ FAIL

**Date:** 2026-12-17 21:48:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | N/A |
| Sample Rate | N/A/sec |
| Health Score | N/A% |
| Threads | N/A |
| Allocations | N/A |

<details>
<summary>CPU Timeline (1 unique values: 49-49 cores)</summary>

```
1797561886 49
1797561891 49
1797561896 49
1797561901 49
1797561906 49
1797561911 49
1797561916 49
1797561921 49
1797561926 49
1797561931 49
1797561936 49
1797561941 49
1797561946 49
1797561951 49
1797561956 49
1797561961 49
1797561966 49
1797561971 49
1797561976 49
1797561981 49
```
</details>

---

