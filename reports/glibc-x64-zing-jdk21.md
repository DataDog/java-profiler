---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 09:09:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 78-87 cores)</summary>

```
1797861863 78
1797861868 78
1797861873 78
1797861878 78
1797861883 78
1797861888 78
1797861893 78
1797861898 78
1797861903 78
1797861908 78
1797861913 78
1797861918 80
1797861923 80
1797861928 82
1797861933 82
1797861938 82
1797861943 82
1797861948 84
1797861953 84
1797861958 84
```
</details>

---

