---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 13:19:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 142 |
| Sample Rate | 2.37/sec |
| Health Score | 148% |
| Threads | 8 |
| Allocations | 85 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 44 |
| Sample Rate | 0.73/sec |
| Health Score | 46% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1797876805 30
1797876810 30
1797876815 30
1797876820 30
1797876825 30
1797876830 30
1797876835 30
1797876840 30
1797876845 30
1797876850 30
1797876855 30
1797876860 30
1797876865 30
1797876870 30
1797876875 30
1797876880 25
1797876885 25
1797876890 25
1797876895 25
1797876900 25
```
</details>

---

