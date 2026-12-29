---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-29 18:51:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 39 |
| Sample Rate | 0.65/sec |
| Health Score | 41% |
| Threads | 11 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (5 unique values: 24-52 cores)</summary>

```
1798588083 52
1798588088 52
1798588093 24
1798588098 24
1798588103 24
1798588108 24
1798588113 24
1798588118 24
1798588123 24
1798588128 26
1798588133 26
1798588138 24
1798588143 24
1798588148 24
1798588153 24
1798588158 24
1798588163 24
1798588168 24
1798588173 24
1798588178 24
```
</details>

---

