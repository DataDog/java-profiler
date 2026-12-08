---
layout: default
title: glibc-x64-openj9-jdk11
---

## glibc-x64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-08 11:30:58 EST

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
| CPU Cores (start) | 31 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 306 |
| Sample Rate | 5.10/sec |
| Health Score | 319% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 346 |
| Sample Rate | 5.77/sec |
| Health Score | 361% |
| Threads | 17 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 31-39 cores)</summary>

```
1796747120 31
1796747125 31
1796747130 31
1796747135 31
1796747140 31
1796747145 31
1796747150 31
1796747155 31
1796747160 31
1796747165 31
1796747170 31
1796747175 39
1796747180 39
1796747185 39
1796747190 39
1796747195 39
1796747200 39
1796747205 39
1796747210 39
1796747215 37
```
</details>

---

