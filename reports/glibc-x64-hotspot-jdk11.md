---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 06:00:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 22 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 142 |
| Sample Rate | 2.37/sec |
| Health Score | 148% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 22-31 cores)</summary>

```
1797936934 22
1797936939 22
1797936944 22
1797936949 22
1797936954 22
1797936959 22
1797936964 22
1797936969 22
1797936974 22
1797936979 22
1797936984 22
1797936989 22
1797936994 22
1797936999 22
1797937004 22
1797937009 22
1797937014 22
1797937019 22
1797937024 22
1797937029 22
```
</details>

---

