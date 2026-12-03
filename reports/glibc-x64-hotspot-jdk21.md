---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-03 00:04:37 EST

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
| CPU Cores (start) | 28 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 9 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 28-37 cores)</summary>

```
1796274029 28
1796274034 28
1796274039 28
1796274044 28
1796274049 28
1796274055 28
1796274060 28
1796274065 28
1796274070 28
1796274075 28
1796274080 28
1796274085 28
1796274090 28
1796274095 28
1796274100 28
1796274105 37
1796274110 37
1796274115 35
1796274120 35
1796274125 37
```
</details>

---

